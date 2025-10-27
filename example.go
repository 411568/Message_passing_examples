ch := make(chan string)

go func() {
    for msg := range ch {
        println("Worker:", msg)
    }
}()

ch <- "Hello"
ch <- "World"
close(ch)