# Алгоритм Краскала (MST)

Реализация алгоритма Краскала на C++17 с DSU и STL.

## Сборка

### Linux
```bash
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)
```

### Windows (VS Developer Command Prompt)
```cmd
mkdir build && cd build
cmake ..
cmake --build . --config Release
```

## Запуск
```bash
./build/main              # интерактивное меню
./build/main --gen 10 20  # CLI: сгенерировать и решить
./build/main --file tests/data/t04_classic_4v.txt
./build/main --benchmark
./build/main --limits
```

## Тесты
```bash
cd build && ctest --output-on-failure
```

## Структура проекта
```
├── CMakeLists.txt
├── include/
│   ├── DSU.h          # система непересекающихся множеств
│   ├── Edge.h         # структура ребра
│   ├── Graph.h        # класс графа + алгоритм Краскала
│   ├── MSTResult.h    # результат и верификация
│   ├── GraphIO.h      # ввод-вывод
│   ├── Generator.h    # генератор тестов
│   ├── Timer.h        # замеры времени
│   └── Menu.h         # UI / CLI
├── src/               # реализация
└── tests/
    ├── data/          # тестовые графы (.txt)
    └── stage*_test.cpp
```

## Формат входного файла
```
n m
u v weight
...
```
