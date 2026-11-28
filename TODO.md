# TODO

## Решено: explicit long names на GCC 16.2

`clap::long_arg("...")` теперь использует `std::define_static_string`: указатель
в аннотации ссылается на строку со статическим хранением, допустимую для
`reflect_constant`, а не на строковый литерал. Фабрика стала `consteval`.

Явные кейсы включены без ограничений по версии GCC. Проверяются также извлечение
имён, длинные строки, дубликаты и недопустимые символы.

```sh
cmake --build build/dev --target longnames
ctest --test-dir build/dev -R "longnames::" --output-on-failure
```
