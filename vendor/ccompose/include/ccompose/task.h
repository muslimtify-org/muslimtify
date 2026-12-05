/* ccompose/task.h: run slow work on worker threads without freezing frames.
 * Part of ccompose, include "ccompose.h" for the whole API. */

#ifndef CCOMPOSE_TASK_H
#define CCOMPOSE_TASK_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Tasks - slow work off the UI thread.
 *
 * A frame must not wait on a file load, a network call or a long
 * computation, or the whole UI stops until it returns. CC_Spawn runs
 * `work` on a worker thread instead. When it returns, the next CC_Begin
 * calls `done` on the UI thread, which is the place to touch app state,
 * Clay or raylib (for example LoadTextureFromImage).
 *
 *     static void load(CC_Task t, void *arg) {
 *         Doc *d = arg;
 *         for (int i = 0; i < d->n && !CC_TaskCancelled(t); i++) {
 *             parse_chunk(d, i);
 *             CC_TaskSetProgress(t, (float)(i + 1) / d->n);
 *         }
 *     }
 *     static void loaded(CC_Task t, void *arg) { show((Doc *)arg); }
 *
 *     if (Button("Open"))
 *         task = CC_Spawn(load, loaded, &doc);
 *     if (CC_TaskRunning(task))
 *         LinearProgress(CC_TaskProgress(task));
 *
 * Rules:
 *   - `work` runs on another thread. It must not call Clay, raylib or any
 *     other ccompose function except CC_TaskCancelled and
 *     CC_TaskSetProgress.
 *   - `arg` is yours. It must stay valid until `done` has run or the task
 *     was cancelled.
 *   - A cancelled task never gets its `done` call. `work` keeps running
 *     until it returns, so long work should check CC_TaskCancelled.
 *   - CC_Shutdown cancels every task and waits for running `work` to
 *     return. Queued work that never started is dropped.
 *
 * A CC_Task is a handle. The zero handle {0} is never a live task, so a
 * zero-initialised CC_Task is safe to pass to every function here. A
 * handle goes stale once its task ends, and functions given a stale
 * handle act as if the task does not exist.
 *
 * Up to CC_TASK_MAX tasks can be queued or running at once. Past that,
 * CC_Spawn returns the zero handle. Web builds without pthreads run one
 * queued task per frame inside CC_Begin, so the frame waits for it there.
 */

#define CC_TASK_MAX 64

typedef struct {
  uint32_t id;
} CC_Task;

typedef void (*CC_TaskFn)(CC_Task task, void *arg);

/* Queue `work` (required) and `done` (may be NULL). Returns the zero
 * handle when `work` is NULL or CC_TASK_MAX tasks are already live. */
CC_Task CC_Spawn(CC_TaskFn work, CC_TaskFn done, void *arg);

/* Ask the task to stop. Its `done` will not be called. */
void CC_TaskCancel(CC_Task task);

/* True once CC_TaskCancel was called or shutdown began. Call from `work`. */
bool CC_TaskCancelled(CC_Task task);

/* Report progress from `work`, from 0 to 1. */
void CC_TaskSetProgress(CC_Task task, float progress);

/* The last value passed to CC_TaskSetProgress, or 0. */
float CC_TaskProgress(CC_Task task);

/* True from CC_Spawn until `done` has run, or until the task is dropped
 * after a cancel. */
bool CC_TaskRunning(CC_Task task);

#ifdef __cplusplus
}
#endif

#endif /* CCOMPOSE_TASK_H */
