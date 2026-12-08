from flask import Flask, request
import redis

app = Flask(__name__)

r = redis.Redis(host='broker', port=6379)

@app.route('/task/<text>')
def add_task(text):
    r.rpush('tasks_queue', text) 
    return f"Задача '{text}' отправлена в очередь!\n"

if __name__ == '__main__':
    app.run(host='0.0.0.0', port=8080)

