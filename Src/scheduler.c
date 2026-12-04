#include "scheduler.h"
#include "main.h"
#include <stddef.h>

static sTask    SCH_tasks_G[SCH_MAX_TASKS];
static uint8_t  SCH_count = 0;
static uint32_t next_task_id = 1;
static uint32_t running_task_id = 0;
static uint8_t  running_task_deleted = 0;

/* Delta-sorted insertion so SCH_Update only inspects index 0 in O(1) */
static uint32_t SCH_Insert_Internal(void (*pFunc)(void), uint32_t delay, uint32_t period, uint32_t taskID) {
    if (pFunc == NULL || SCH_count >= SCH_MAX_TASKS) {
        return 0;
    }

    __disable_irq();

    uint8_t pos = 0;
    uint32_t rem = delay;
    while (pos < SCH_count && rem >= SCH_tasks_G[pos].Delay) {
        rem -= SCH_tasks_G[pos].Delay;
        pos++;
    }

    for (uint8_t i = SCH_count; i > pos; i--) {
        SCH_tasks_G[i] = SCH_tasks_G[i - 1];
    }

    if (pos < SCH_count) {
        SCH_tasks_G[pos + 1].Delay -= rem;
    }

    SCH_tasks_G[pos].pTask  = pFunc;
    SCH_tasks_G[pos].Delay  = rem;
    SCH_tasks_G[pos].Period = period;
    SCH_tasks_G[pos].RunMe  = (pos == 0 && rem == 0) ? 1 : 0;
    SCH_tasks_G[pos].TaskID = taskID;
    SCH_count++;

    __enable_irq();
    return taskID;
}

void SCH_Init(void) {
    __disable_irq();
    SCH_count = 0;
    next_task_id = 1;
    running_task_id = 0;
    running_task_deleted = 0;
    __enable_irq();
}

uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD) {
    uint32_t id = next_task_id++;
    if (next_task_id == 0) next_task_id = 1;
    return SCH_Insert_Internal(pFunc, DELAY, PERIOD, id);
}

uint8_t SCH_Delete_Task(uint32_t taskID) {
    if (taskID == 0) return 0;

    __disable_irq();
    if (taskID == running_task_id) {
        running_task_deleted = 1;
        __enable_irq();
        return 1;
    }

    for (uint8_t i = 0; i < SCH_count; i++) {
        if (SCH_tasks_G[i].TaskID == taskID) {
            if (i + 1 < SCH_count) {
                SCH_tasks_G[i + 1].Delay += SCH_tasks_G[i].Delay;
            }
            for (uint8_t j = i; j + 1 < SCH_count; j++) {
                SCH_tasks_G[j] = SCH_tasks_G[j + 1];
            }
            SCH_count--;
            if (SCH_count > 0 && SCH_tasks_G[0].Delay == 0) {
                SCH_tasks_G[0].RunMe = 1;
            }
            __enable_irq();
            return 1;
        }
    }
    __enable_irq();
    return 0;
}

void SCH_Update(void) {
    if (SCH_count == 0) return;
    if (SCH_tasks_G[0].Delay > 0) {
        SCH_tasks_G[0].Delay--;
    }
    if (SCH_tasks_G[0].Delay == 0) {
        SCH_tasks_G[0].RunMe = 1;
    }
}

void SCH_Dispatch_Tasks(void) {
    while (SCH_count > 0 && SCH_tasks_G[0].RunMe > 0) {
        __disable_irq();
        sTask current = SCH_tasks_G[0];
        for (uint8_t i = 0; i + 1 < SCH_count; i++) {
            SCH_tasks_G[i] = SCH_tasks_G[i + 1];
        }
        SCH_count--;
        if (SCH_count > 0 && SCH_tasks_G[0].Delay == 0) {
            SCH_tasks_G[0].RunMe = 1;
        }
        running_task_id = current.TaskID;
        running_task_deleted = 0;
        __enable_irq();

        if (current.pTask != NULL) {
            current.pTask();
        }

        if (current.Period > 0 && !running_task_deleted) {
            SCH_Insert_Internal(current.pTask, current.Period, current.Period, current.TaskID);
        }
        running_task_id = 0;
    }
}
