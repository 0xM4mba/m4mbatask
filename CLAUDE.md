# CLAUDE.md

In this folder is a file: `TMOG-Task-Manager-Linux-x86_64.AppImage`

This is `@davepl1968`'s "Taskmanager OG".

However, it cannot run on my machine, and I do not want to upgrade my box just to run it.

So, we're going to reverse-engineer it so we can get it into a state that can build and run on my box. 

Whatever action-items need to be done, we will plan them out in a checkbox-list fashion, including individual unit tests, and re-build Taskmanager OG in a way that:

1. Minimizes dependencies
2. Allows for older compilers and tools to still build it
3. Is Linux-only (we don't care about Windows or macOS)

The source code is currently private, so our goal is to re-construct the source from this .AppImage.

By the end of the project, I should be able to simply build and run "evildojo-tmog" by doing something like:

```
make
./evildojo-tmog
```

