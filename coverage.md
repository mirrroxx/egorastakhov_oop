# Покрытие тестами журнала посещаемости

Прошли **38 из 38** тестов GoogleTest в шести наборах. Измерение выполнено на macOS arm64 в сборке Debug с Apple Clang 16, Qt 6.12.1 и LLVM Coverage. В расчёт входят четыре файла библиотеки `attendance_core`. Заголовки, окно Qt, точка входа, сторонние библиотеки и сами тесты исключены.

| Файл | Строки | Функции | Ветви |
| --- | ---: | ---: | ---: |
| `src/Journal.cpp` | 53/53 · 100 % | 14/14 · 100 % | 28/28 · 100 % |
| `src/Summary.cpp` | 7/7 · 100 % | 1/1 · 100 % | 2/2 · 100 % |
| `src/RepositoryFactory.cpp` | 22/22 · 100 % | 4/4 · 100 % | нет ветвей |
| `src/SqliteRepository.cpp` | 199/205 · 97,07 % | 19/19 · 100 % | 34/40 · 85,00 % |
| **Итого** | **281/287 · 97,91 %** | **38/38 · 100 %** | **64/70 · 91,43 %** |

Тесты воспроизводят ошибку открытия базы, нарушения ограничений, откат при пустой группе, обновление старой схемы и чтение после повторного запуска. Шесть непосещённых строк относятся к ошибкам подготовки SQL-запроса, начала транзакции и её фиксации. Покрытие не оценивает действия пользователя в окне или внутренний код SQLite.

## Повторное измерение

Выполните из корня проекта в терминале macOS с установленными инструментами Xcode:

```bash
cmake -S . -B build-coverage -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON
cmake --build build-coverage --target attendance_tests --parallel
LLVM_PROFILE_FILE=build-coverage/tests.profraw ./build-coverage/tests/attendance_tests
xcrun llvm-profdata merge -sparse build-coverage/tests.profraw -o build-coverage/tests.profdata
xcrun llvm-cov report build-coverage/tests/attendance_tests \
  -instr-profile=build-coverage/tests.profdata \
  src/Journal.cpp src/Summary.cpp src/RepositoryFactory.cpp src/SqliteRepository.cpp
```

Для просмотра строк с числом выполнений замените `report` на `show`. На Linux с Clang используйте `llvm-profdata` и `llvm-cov` той же версии, что и компилятор, без префикса `xcrun`. Для GCC предусмотрены флаги `--coverage` и отдельное измерение через gcov:

```bash
cmake -S . -B build-gcc -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON
cmake --build build-gcc --target attendance_tests --parallel
./build-gcc/tests/attendance_tests
gcov -b -c build-gcc/CMakeFiles/attendance_core.dir/src/*.gcno
```

Используйте чистый каталог GCC для нового замера. Разные компиляторы и версии драйвера SQLite могут давать разные показатели ветвления.
