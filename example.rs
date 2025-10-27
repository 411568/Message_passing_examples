use std::sync::mpsc;
use std::thread;

let (tx, rx) = mpsc::channel();

thread::spawn(move || {
    for msg in rx {
        println!("Worker: {}", msg);
    }
});

tx.send("Hello").unwrap();
tx.send("World").unwrap();