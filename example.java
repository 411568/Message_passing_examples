BlockingQueue<String> queue = new LinkedBlockingQueue<>();

new Thread(() -> {
    try {
        while (true) {
            String msg = queue.take();
            if (msg.equals("STOP")) break;
            System.out.println("Worker: " + msg);
        }
    } catch (InterruptedException e) {}
}).start();

queue.put("Hello");
queue.put("World");
queue.put("STOP");