import json
import math
import socket
import sys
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
    # Ожидание задачи в BRPOP без таймаута чтения сокета.
    socket_timeout=None,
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

    while True:
        _, message = r.brpop(QUEUE, timeout=0)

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


if __name__ == "__main__":
    worker()
