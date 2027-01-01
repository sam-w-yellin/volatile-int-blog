# Dependency Inversion in C, Part 2

Build with Make and a C17 compiler. Run in the repository root. Each demo
**overwrites** a.log and b.log in the current directory.

```sh
make
./context_demo
cat a.log b.log
./bundled_demo
cat a.log b.log
./demo
cat a.log b.log
make test
```

All three demos put `A started` and `A finished` in a.log and only `B started`
in b.log. The test runs each program twice in a temporary directory and
checks the contents and the exit status when b.log cannot be opened.

- [Explicit context](app/context.c) passes the callback table and state separately.
- [Bundled context](app/bundled.c) pairs them in a public struct owned by main.
- [Opaque handle](app/main.c) lets the [factory](plugins/file_logger/src/file_logger_factory.c)
  pair them. The caller owns the handle and keeps the filename alive until destruction.
  Pass only handles from this factory or NULL to file_logger_destroy.
- [Worker](core/components/worker/src/worker.c) builds without the plugin or private
  include directories. Run `nm -u worker.o` to inspect its dependencies.

## Who defines `logger_t`?

The logger component owns the type. Its [public header](core/components/logger/include/complete_logger_interface.h)
declares `typedef struct logger logger_t;`. That gives `main` and the worker enough
information to hold a pointer. The [private header](core/components/logger/private/logger_internal.h)
completes the same struct with two members, `ops` and `context`. Both
`logger_log` and the factories include this header.

Each implementation defines its own enclosing type and factory. The
[file factory](plugins/file_logger/src/file_logger_factory.c) embeds a
`logger_t base` in a `file_logger_t` alongside the file context. It allocates
the whole object, sets up the callback table and context, and returns
`&instance->base`. Only the factory needs to know the size of `file_logger_t`.

The demo calls the file factory twice. With a hypothetical UART implementation,
`main` could instead call `file_logger_create("a.log")` and `uart_logger_create(115200)`.
Each factory takes its own configuration and returns a `logger_t *`. After
checking for NULL, `main` can pass either pointer to the worker. When the
workers finish, each logger goes back to its corresponding destroy function.

See [Part 1](https://www.volatileint.dev/posts/dependency-inversion-c/) for the original fixed-path example.
