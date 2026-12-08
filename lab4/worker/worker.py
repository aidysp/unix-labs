import redis
import time
import socket

r = redis.Redis(host='broker', port=6379)
worker_id = socket.gethostname()

print(f"[{worker_id}] Работник запущен и ждёт задачи...", flush=True)

while True:
    try: 
        item = r.blpop('tasks_queue', timeout=5)
        if item is None:
            continue

        _, task = item
        task_str = task.decode('utf-8')
        print(f"[{worker_id}] Взял задачу: {task_str}. Обрабатываю...", flush=True)
        time.sleep(3)
        print(f"[{worker_id}] Готово: {task_str.upper()}", flush=True)
    except redis.exceptions.RedisError as e:
        print(f"[{worker_id}] Ошибка подключения к Redis: {e}. Переподключаюсь...", flush=True)
        time.sleep(2)

