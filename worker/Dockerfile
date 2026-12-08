FROM python:3.11-slim
RUN pip install redis
COPY worker.py /worker.py
CMD ["python", "-u", "/worker.py"]

