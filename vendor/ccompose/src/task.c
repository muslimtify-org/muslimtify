/* task.c: a small worker pool behind CC_Spawn.
 *
 * Every slot and queue field is guarded by one lock. Workers take the
 * oldest queued slot, run it unlocked, and mark it finished. CC_Begin
 * calls cc__task_poll, which frees finished slots and runs their `done`
 * callbacks on the UI thread.
 *
 * This file does not include internal.h: that pulls in raylib.h, whose
 * names clash with windows.h. */

#include "ccompose/task.h"

#include <stdio.h>

#if defined(__EMSCRIPTEN__) && !defined(__EMSCRIPTEN_PTHREADS__)
#define CC__TASK_INLINE 1
#elif defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <pthread.h>
#endif

/* Called from core.c. Declared in internal.h too. */
bool cc__task_poll(void);
void cc__task_shutdown(void);

/* vibekit: fixed pool of 4 workers, size it from the core count if apps
 * queue many CPU-bound tasks at once */
#define CC__TASK_WORKERS 4
#define CC__GEN_MASK 0xFFFFFFu

typedef enum {
  CC__SLOT_FREE,
  CC__SLOT_QUEUED,
  CC__SLOT_RUNNING,
  CC__SLOT_FINISHED,
} CC__SlotState;

typedef struct {
  uint32_t gen; /* bumped each time the slot is freed, never 0 */
  CC__SlotState state;
  bool cancelled;
  float progress;
  uint64_t seq; /* spawn order, so workers take the oldest first */
  CC_TaskFn work;
  CC_TaskFn done;
  void *arg;
} CC__Slot;

static CC__Slot cc__slots[CC_TASK_MAX];
static uint64_t cc__next_seq = 0;
static bool cc__stopping = false;

/* ---------- platform shim ---------- */

#if defined(CC__TASK_INLINE)

static void cc__lock(void) {}
static void cc__unlock(void) {}
static void cc__wake_one(void) {}

#elif defined(_WIN32)

static SRWLOCK cc__mutex = SRWLOCK_INIT;
static CONDITION_VARIABLE cc__cond = CONDITION_VARIABLE_INIT;
static HANDLE cc__workers[CC__TASK_WORKERS];
static int cc__worker_count = 0;

static void cc__lock(void) { AcquireSRWLockExclusive(&cc__mutex); }
static void cc__unlock(void) { ReleaseSRWLockExclusive(&cc__mutex); }
static void cc__wait(void) {
  SleepConditionVariableSRW(&cc__cond, &cc__mutex, INFINITE, 0);
}
static void cc__wake_one(void) { WakeConditionVariable(&cc__cond); }
static void cc__wake_all(void) { WakeAllConditionVariable(&cc__cond); }

#else

static pthread_mutex_t cc__mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cc__cond = PTHREAD_COND_INITIALIZER;
static pthread_t cc__workers[CC__TASK_WORKERS];
static int cc__worker_count = 0;

static void cc__lock(void) { pthread_mutex_lock(&cc__mutex); }
static void cc__unlock(void) { pthread_mutex_unlock(&cc__mutex); }
static void cc__wait(void) { pthread_cond_wait(&cc__cond, &cc__mutex); }
static void cc__wake_one(void) { pthread_cond_signal(&cc__cond); }
static void cc__wake_all(void) { pthread_cond_broadcast(&cc__cond); }

#endif

/* ---------- slots, all called with the lock held ---------- */

static CC_Task cc__handle(int i) {
  return (CC_Task){.id = (cc__slots[i].gen << 8) | (uint32_t)i};
}

static CC__Slot *cc__find(CC_Task t) {
  uint32_t i = t.id & 0xFFu;
  if (t.id == 0 || i >= CC_TASK_MAX)
    return NULL;
  CC__Slot *s = &cc__slots[i];
  if (s->state == CC__SLOT_FREE || s->gen != (t.id >> 8))
    return NULL;
  return s;
}

static void cc__free(CC__Slot *s) {
  s->state = CC__SLOT_FREE;
  s->gen = (s->gen & CC__GEN_MASK) + 1u;
  if (s->gen > CC__GEN_MASK)
    s->gen = 1u;
}

/* Oldest queued slot, or -1. */
static int cc__next_queued(void) {
  int best = -1;
  for (int i = 0; i < CC_TASK_MAX; i++) {
    if (cc__slots[i].state == CC__SLOT_QUEUED &&
        (best < 0 || cc__slots[i].seq < cc__slots[best].seq))
      best = i;
  }
  return best;
}

/* Take slot i off the queue and run it. Unlocks around `work`. */
static void cc__run(int i) {
  CC__Slot *s = &cc__slots[i];
  if (s->cancelled) {
    s->state = CC__SLOT_FINISHED;
    return;
  }
  s->state = CC__SLOT_RUNNING;
  CC_Task t = cc__handle(i);
  CC_TaskFn work = s->work;
  void *arg = s->arg;
  cc__unlock();
  work(t, arg);
  cc__lock();
  s->state = CC__SLOT_FINISHED;
}

/* ---------- workers ---------- */

#if !defined(CC__TASK_INLINE)

static void cc__worker_loop(void) {
  cc__lock();
  while (!cc__stopping) {
    int i = cc__next_queued();
    if (i < 0) {
      cc__wait();
      continue;
    }
    cc__run(i);
  }
  cc__unlock();
}

#if defined(_WIN32)
static DWORD WINAPI cc__worker_main(LPVOID unused) {
  (void)unused;
  cc__worker_loop();
  return 0;
}
static bool cc__start_worker(int i) {
  cc__workers[i] = CreateThread(NULL, 0, cc__worker_main, NULL, 0, NULL);
  return cc__workers[i] != NULL;
}
static void cc__join_worker(int i) {
  WaitForSingleObject(cc__workers[i], INFINITE);
  CloseHandle(cc__workers[i]);
}
#else
static void *cc__worker_main(void *unused) {
  (void)unused;
  cc__worker_loop();
  return NULL;
}
static bool cc__start_worker(int i) {
  return pthread_create(&cc__workers[i], NULL, cc__worker_main, NULL) == 0;
}
static void cc__join_worker(int i) { pthread_join(cc__workers[i], NULL); }
#endif

/* Start the pool on first use. Lock held. False if no worker started. */
static bool cc__ensure_workers(void) {
  while (cc__worker_count < CC__TASK_WORKERS) {
    if (!cc__start_worker(cc__worker_count)) {
      fprintf(stderr, "ccompose: could not start task worker thread\n");
      break;
    }
    cc__worker_count++;
  }
  return cc__worker_count > 0;
}

#endif /* !CC__TASK_INLINE */

/* ---------- public API ---------- */

CC_Task CC_Spawn(CC_TaskFn work, CC_TaskFn done, void *arg) {
  if (work == NULL)
    return (CC_Task){0};
  cc__lock();
#if !defined(CC__TASK_INLINE)
  if (cc__stopping || !cc__ensure_workers()) {
    cc__unlock();
    return (CC_Task){0};
  }
#endif
  for (int i = 0; i < CC_TASK_MAX; i++) {
    CC__Slot *s = &cc__slots[i];
    if (s->state != CC__SLOT_FREE)
      continue;
    if (s->gen == 0)
      s->gen = 1;
    s->state = CC__SLOT_QUEUED;
    s->cancelled = false;
    s->progress = 0.0f;
    s->seq = cc__next_seq++;
    s->work = work;
    s->done = done;
    s->arg = arg;
    CC_Task t = cc__handle(i);
    cc__wake_one();
    cc__unlock();
    return t;
  }
  cc__unlock();
  return (CC_Task){0};
}

void CC_TaskCancel(CC_Task task) {
  cc__lock();
  CC__Slot *s = cc__find(task);
  if (s)
    s->cancelled = true;
  cc__unlock();
}

bool CC_TaskCancelled(CC_Task task) {
  cc__lock();
  CC__Slot *s = cc__find(task);
  /* A stale handle means the task is gone, which work should treat as
   * a reason to stop. */
  bool out = s == NULL || s->cancelled || cc__stopping;
  cc__unlock();
  return out;
}

void CC_TaskSetProgress(CC_Task task, float progress) {
  if (progress < 0.0f)
    progress = 0.0f;
  if (progress > 1.0f)
    progress = 1.0f;
  cc__lock();
  CC__Slot *s = cc__find(task);
  if (s)
    s->progress = progress;
  cc__unlock();
}

float CC_TaskProgress(CC_Task task) {
  cc__lock();
  CC__Slot *s = cc__find(task);
  float out = s ? s->progress : 0.0f;
  cc__unlock();
  return out;
}

bool CC_TaskRunning(CC_Task task) {
  cc__lock();
  bool out = cc__find(task) != NULL;
  cc__unlock();
  return out;
}

/* ---------- called by core.c ---------- */

bool cc__task_poll(void) {
  typedef struct {
    CC_Task task;
    CC_TaskFn done;
    void *arg;
  } Ready;
  Ready ready[CC_TASK_MAX];
  int n = 0;

  cc__lock();
#if defined(CC__TASK_INLINE)
  int q = cc__next_queued();
  if (q >= 0)
    cc__run(q);
#endif
  for (int i = 0; i < CC_TASK_MAX; i++) {
    CC__Slot *s = &cc__slots[i];
    if (s->state != CC__SLOT_FINISHED)
      continue;
    if (!s->cancelled && s->done)
      ready[n++] = (Ready){cc__handle(i), s->done, s->arg};
    cc__free(s);
  }
  bool busy = false;
  for (int i = 0; i < CC_TASK_MAX; i++)
    if (cc__slots[i].state != CC__SLOT_FREE)
      busy = true;
  cc__unlock();

  /* Unlocked, so a done callback may spawn or cancel tasks. */
  for (int i = 0; i < n; i++)
    ready[i].done(ready[i].task, ready[i].arg);
  return busy || n > 0;
}

void cc__task_shutdown(void) {
  cc__lock();
  cc__stopping = true;
  for (int i = 0; i < CC_TASK_MAX; i++)
    cc__slots[i].cancelled = true;
#if !defined(CC__TASK_INLINE)
  cc__wake_all();
  int count = cc__worker_count;
  cc__unlock();
  for (int i = 0; i < count; i++)
    cc__join_worker(i);
  cc__lock();
  cc__worker_count = 0;
#endif
  for (int i = 0; i < CC_TASK_MAX; i++) {
    if (cc__slots[i].state != CC__SLOT_FREE)
      cc__free(&cc__slots[i]);
  }
  cc__stopping = false;
  cc__unlock();
}
