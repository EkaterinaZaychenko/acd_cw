# Алгоритм Краскала (MST)

Реализация алгоритма Краскала на C++17 с DSU и STL.

## Сборка

### Linux

```bash
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)

<d0>###<a1>Windows (VS Developer Command Prompt)
mkdir build && cd build
cmake ..
cmake --build . --config Release

�###�Cтруктура проекта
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
