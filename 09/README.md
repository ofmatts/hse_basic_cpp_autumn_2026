# ДЗ 9 - AVL

- `avl.hpp` - дерево и двунаправленные итераторы
- `allocator.hpp` - свой аллокатор
- `test.cpp` - тесты

Сборка и запуск:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Методы `height()` и `check_avl()` нужны только для проверки дерева в тестах.
