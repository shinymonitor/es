# esvm

ES runtime for desktop

RAM is exactly the program image and a run past it is unchecked unless `ES_ENABLE_SAFER` is defined

The header implements `ESVM_input` and `ESVM_output`, the I/O functions passed to `ES_run` (`es.h`): the ES I/O standard version 1, described in
[IO.md](IO.md)
