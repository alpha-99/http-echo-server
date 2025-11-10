
## build
```shell
mkdir build && cd build && cmake .. && cmake --build .
```

## Run Server

```shell
./build/main thread_count=4
```

## Test

```shell
ab -c 50 -n 100 http://127.0.0.1:8080/?num=40
```


