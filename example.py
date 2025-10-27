from queue import Queue
from threading import Thread

def worker(q):
    while True:
        msg = q.get()
        if msg == "STOP": break
        print("Worker:", msg)
        q.task_done()

q = Queue()
Thread(target=worker, args=(q,)).start()
q.put("Hello")
q.put("World")
q.put("STOP")