import json
import math
import socket
import signal
import time
from uuid import uuid4

import redis
from fastapi import FastAPI, HTTPException
from pydantic import BaseModel, Field

app = FastAPI()

r = redis.Redis(
    host="redis",
    port=6379,
    decode_responses=True,
    # Таймаут сокета больше таймаута BRPOP (1 секунда).
    socket_timeout=5,
    socket_connect_timeout=5
)

QUEUE = "tasks"


class Task(BaseModel):
    n: int = Field(ge=0, le=1000)


# Создание задачи
@app.post("/tasks", status_code=202)
def create_task(task: Task):
    task_id = str(uuid4())

    data = {
        "id": task_id,
        "n": task.n,
        "status": "pending"
    }

    with r.pipeline() as pipe:
        pipe.set(f"task:{task_id}", json.dumps(data))
        pipe.lpush(QUEUE, json.dumps(data))
        pipe.execute()

    return data


# Получение результата задачи
@app.get("/tasks/{task_id}")
def get_task(task_id: str):
    data = r.get(f"task:{task_id}")

    if data is None:
        raise HTTPException(
            status_code=404,
            detail="Task not found"
        )

    return json.loads(data)


# Логика контейнера-работника
def worker():
    worker_id = socket.gethostname()

    stop_requested = False

    def request_shutdown(signum, frame):
        nonlocal stop_requested
        # В обработчике только устанавливаем флаг: никаких операций ввода-вывода.
        stop_requested = True

    previous_handlers = {
        sig: signal.signal(sig, request_shutdown)
        for sig in (signal.SIGTERM, signal.SIGINT)
    }

    try:
        while not stop_requested:
            item = r.brpop(QUEUE, timeout=1)
            if item is None:
                continue

            # Уже извлечённую задачу завершаем даже после сигнала остановки.
            _, message = item

            task = json.loads(message)
            key = f"task:{task['id']}"

            task.update(
                status="processing",
                worker=worker_id
            )

            r.set(key, json.dumps(task))

            print(
                f"[{worker_id}] Processing {task['id']}",
                flush=True
            )

            time.sleep(2)

            task.update(
                status="done",
                result=str(math.factorial(task["n"]))
            )

            r.set(key, json.dumps(task))

            print(
                f"[{worker_id}] Completed {task['id']}",
                flush=True
            )

    finally:
        r.close()
        for sig, handler in previous_handlers.items():
            signal.signal(sig, handler)
        print(f"[{worker_id}] Worker stopped", flush=True)


if __name__ == "__main__":
    worker()
