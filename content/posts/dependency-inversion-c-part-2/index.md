---
title: "Dependency Inversion in C, Part 2: From Function Pointers to Opaque Types"
description: "Learn how to create complex implementations of simple interfaces in C."
date: 2026-12-31T12:00:00-08:00
draft: false
tags: ["C","architecture","embedded", "dependency", "inversion"]
---

Implementing loosely coupled software components in C can be more challenging than in other languages with first-class support for interfaces. In [Part One]({{< ref "/posts/dependency-inversion-c" >}}), we explored how to apply the dependency inversion principle in C and decouple a component's interface from its implementation.

In that article, we implemented two loggers. One logged to stdout, and one to a file named `log.txt`. We accomplished the high-level goal of separating the logger's implementation details from the applications consuming the interface. That article omitted a critical detail about implementing dependency-inverted interfaces of any significant complexity in C — how to handle state. This post will demonstrate a few ways to address this capability.

Here's a motivating scenario. Suppose I want one worker to log to `a.log` and another to `b.log`. I want to use the same file logger implementation for both. Where do I put the filename? We'll start with a very simple solution and build up to something more ergonomic. 

## Revisiting the "Simple" File Logger

In our [original file logger](https://github.com/sam-w-yellin/dependency-inversion-c/blob/cbc2fe01f7f466f212a3ceb79d874f95fb4bca96/plugins/file_logger/src/file_logger.c), the filename was a file-scope variable, providing no per-target configurability.

{{< highlight c >}}
{{<readfile "dependency-inversion-c/core/components/logger/include/logger_interface.h" >}}
{{< /highlight >}}

We could add a filename parameter to `init`. But that pollutes the interface with implementation-specific details. What would the stdout logger do with it? And when we add a UART logger, are we going to add a baud rate to the [logger interface](https://github.com/sam-w-yellin/dependency-inversion-c/blob/cbc2fe01f7f466f212a3ceb79d874f95fb4bca96/core/components/logger/include/logger_interface.h) too?

## Adding Context

We do need to extend the interface *somehow*. C gives us a way to pass a pointer to an object without specifying its type in the interface. Let's start with a very basic approach. We'll add a `void *context` to each callback. To keep the example focused on the filename, I've dropped the module name from Part One. Both callbacks now return a `bool` so we can tell if a file operation failed.

{{< highlight c >}}
{{<readfile "dependency-inversion-c-part-2/core/components/logger/include/context_logger_interface.h" >}}
{{< /highlight >}}

For our file logger, the `context` pointer only contains a filename.

{{< highlight c >}}
{{<readfile "dependency-inversion-c-part-2/plugins/file_logger/include/file_logger.h" >}}
{{< /highlight >}}

The callbacks convert the `void*` to the implementation's required type.

{{< highlight c >}}
{{<readfile "dependency-inversion-c-part-2/plugins/file_logger/src/file_logger.c" >}}
{{< /highlight >}}

Critically, while we've got *one* table of function pointers, `file_logger`, we have *two* contexts. We can alternate between them.

{{< highlight c >}}
{{<readfile "dependency-inversion-c-part-2/app/context.c" >}}
{{< /highlight >}}

There are some drawbacks to this approach. The compiler is perfectly happy to let us log "A finished" to the "wrong" file. A programmer can just pass the incorrect context pointer instance. Even worse, there's no type safety. You can declare an `int count` and pass `&count` as the context with no compile-time checks. An implementation expecting a string will try to interpret the `int` as a `char*` (clearly wrong and UB!).

## A Context-Inclusive Interface

A straightforward simplification of the interface is to pass a single struct bundling the implementation and context pointers together.

{{< highlight c >}}
{{<readfile "dependency-inversion-c-part-2/core/components/logger/include/bundled_logger_interface.h" >}}
{{< /highlight >}}

Coupling the pointers under a single struct materially improves the ergonomics of the interface. There's only one point in the code where we couple the context to the implementation — when we instantiate the struct. That's the one place we can pair a context with the wrong implementation. 

{{< highlight c >}}
{{<readfile "dependency-inversion-c-part-2/app/bundled.c" >}}
{{< /highlight >}}

## Removing Context

The context/implementation bundle struct is pretty nice, but we can do better. The presence of a `void*` in the "user-facing" struct is undesirable. We really want to hide that implementation detail from any consumer. Here's a possible approach.

{{< highlight c >}}
{{<readfile "dependency-inversion-c-part-2/core/components/logger/include/complete_logger_interface.h" >}}
{{< /highlight >}}

How can this work? Where's the definition of `struct logger`? As far as the worker is concerned, `logger_t` is an *incomplete type*. It can pass around a pointer to one, but it can't take `sizeof(logger_t)` or access members of the struct. That means we need another layer of indirection to actually utilize the `logger_t` and access its underlying members. 

Here's such an example. We have a `logger_t` and a `logger_log` function acting as that indirection point. 

{{< highlight c >}}
{{<readfile "dependency-inversion-c-part-2/core/components/worker/src/worker.c" >}}
{{< /highlight >}}

Now there's exactly one place where we have to pass the context along when we log a message. 

{{< highlight c >}}
{{<readfile "dependency-inversion-c-part-2/core/components/logger/src/complete_logger_interface.c" >}}
{{< /highlight >}}

### Two Interfaces

We need to consider how an actual program consisting of the abstract interface, multiple logger implementations, and multiple consumers is structured. How do you construct a program that may have two different logger implementations?

The logging interface itself owns the definition of `logger_t`. The line `typedef struct logger logger_t;` in the public header gives us a name for the type. The logger component completes that same `struct logger` in its private header, `logger_internal.h`. But that header isn't exposed to components in need of a logger.

{{< highlight c >}}
{{<readfile "dependency-inversion-c-part-2/core/components/logger/private/logger_internal.h" >}}
{{< /highlight >}}

Notice that there's no filename or baud rate in here. We've just taken the two members of `bundled_logger_t` and moved them behind the interface. We've got two separate interfaces now. The *consumer-facing interface* lets components log messages with just a pointer to an incomplete `logger_t`. The *implementation-facing interface* gives `logger_log` and the factory functions the complete definition of `logger_t`. 

The components yielding loggers are called *factory functions*. We'll give each implementation its own factory function producing instances of a logger. Here's a factory function for our file logger. 

Note: I used `malloc` to keep the example short. On an embedded target, the factory could instead allocate instances from a statically allocated, fixed-size pool or use static registration at link time.

{{< highlight c >}}
{{<readfile "dependency-inversion-c-part-2/plugins/file_logger/src/file_logger_factory.c" >}}
{{< /highlight >}}

We allocate a `file_logger_t`, which gives us space for both the logger and its context. Once we've paired the file logger's callbacks with that context, we return a pointer to the embedded `logger_t`. A similar function could yield UART-based loggers.

It is critical that `base` be the first member of the struct here. Take a look at `file_logger_destroy`. All we get back from the caller is the pointer to `base`. C lets us convert a pointer to the first member back to a pointer to the enclosing struct. That's how we get back to the `file_logger_t` we allocated in `file_logger_create`. This technique is known as *intrusive polymorphism*. 

Suppose we added a UART logger alongside our file logger. Here's what the two calls in `main` might look like.
```c
logger_t *file = file_logger_create("a.log");
logger_t *uart = uart_logger_create(115200);
```

### Who Includes What?

The notion of two "layers" of interfaces is a bit confusing. Let's go back to the hypothetical program where one worker logs to a file and the other logs over a UART and explore which headers and definitions are visible to whom. Each arrow below means “includes.” 

{{< mermaid >}}
flowchart LR
    W["worker.c"] --> WH["worker.h"]
    M["main.c"] --> WH
    M --> FH["file_logger_factory.h"]
    M --> UH["uart_logger_factory.h"]
    F["file_logger_factory.c"] --> FH
    U["uart_logger_factory.c"] --> UH
    F --> I["Implementation-facing<br/>logger_internal.h<br/>Defines struct logger"]
    U --> I
    L["complete_logger_interface.c"] --> I
    WH --> P["Consumer-facing<br/>complete_logger_interface.h<br/>Declares struct logger"]
    FH --> P
    UH --> P
    I --> P
    classDef consumer fill:#def2ff,stroke:#28618c,color:#103954
    classDef implementation fill:#ffebcb,stroke:#a5590a,color:#442600
    classDef declarations fill:#f5f6f8,stroke:#848d98,color:#253041
    class W,M,P consumer
    class F,U,L,I implementation
    class WH,FH,UH declarations
    style I stroke-width:3px
    style P stroke-width:3px
{{< /mermaid >}}

**Blue** files only need the consumer-facing interface. They can pass a `logger_t *` around. **Orange** files also need the implementation-facing interface. They can access the members of `struct logger`. The gray headers expose the worker and factory functions to both groups without exposing the layout of `struct logger`.

## Putting It All Together

Let's go back to our original problem. We want one worker to log to `a.log` and the other to `b.log`. Here's a `main.c` that defines such a system.

{{< highlight c >}}
{{<readfile "dependency-inversion-c-part-2/app/main.c" >}}
{{< /highlight >}}

Let's follow those pointers again. Each worker gets one pointer. Inside each `file_logger_t`, the `context` pointer points right back into the same allocation. Follow the `ops` pointers and you end up at the same table from either worker.

{{< mermaid >}}
flowchart TD
    A["Worker A call"] -->|a| LA
    B["Worker B call"] -->|b| LB
    subgraph FA["file_logger_t"]
        LA["base"] -->|context| CA["a.log"]
    end
    subgraph FB["file_logger_t"]
        LB["base"] -->|context| CB["b.log"]
    end
    LA -->|ops| Ops["file_logger"]
    LB -->|ops| Ops
{{< /mermaid >}}

It's now impossible for a consumer of the logging interface to supply an incorrect context type. The responsibility for correctly associating a context with an implementation lies entirely within the implementation.

## Conclusion

We've now implemented a complete logging interface capable of arbitrary implementation complexity behind a simple interface. I find this to be a really compelling motivator for C++ over C. It provides abstract base classes, virtual function tables, and constructors and destructors as native language facilities. Interfaces are hard when your language has no first-class support. But if a different language isn't an option, hopefully the patterns here can help you with your own projects!

You can [find the complete source code on GitHub](https://github.com/sam-w-yellin/dependency-inversion-c-part-2) to try it yourself. If you found this article valuable, consider subscribing to the [newsletter](/newsletter/) to hear about new posts!
