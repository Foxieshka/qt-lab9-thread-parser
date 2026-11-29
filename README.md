# ThreadParser — парсинг большого файла в фоне (QThread + moveToThread)

Лабораторная работа №9 по дисциплине «Основы кроссплатформенного программирования».

Приложение считает частоту слов в большом текстовом файле (десятки мегабайт) в
отдельном потоке: интерфейс не замерзает, прогресс идёт в `QProgressBar`, топ-10
слов показывается в таблице. Рабочий объект `FileParser` **не наследует QThread**,
а переносится в поток через `moveToThread()`; наружу он общается только сигналами
(`progressChanged`, `finished`, `errorOccurred`), которые доставляются в главный
поток через `Qt::QueuedConnection`.

## Требования

* Qt 5.15 или Qt 6.x (модуль `widgets`);
* компилятор с поддержкой C++17 (MSVC 2019/2022, MinGW, GCC, Clang);
* qmake.

## Сборка

### Qt Creator

1. `File → Open File or Project…` → `ThreadParser.pro`.
2. Выбрать kit с Qt и C++17.
3. `Build → Clean All`, затем `Build → Rebuild All`.

### Командная строка (Windows, MSVC)

```bat
call "C:\Qt\6.8.3\msvc2022_64\bin\qmake.exe" ThreadParser.pro
nmake
```

### Linux/macOS

```sh
qmake ThreadParser.pro
make -j4
```

## Запуск

```bat
build\ThreadParser.exe
```

`CONFIG += c++17 console`: журнал `qDebug()` печатается в консоль и дублируется
в окне.

## Как пользоваться

| Элемент | Действие |
|---|---|
| «Обзор…» | выбрать существующий текстовый файл |
| «Сгенерировать 20 МБ» | создать тестовый файл в `QDir::temp()` |
| «Старт» | запустить разбор в рабочем потоке |
| «Стоп» | попросить поток остановиться (кооперативно, флаг `QAtomicInt`) |
| Прогресс-бар | обновляется из потока сигналом `progressChanged` |
| Таблица | топ-10 слов по частоте |
| Журнал | `[INIT]`, `[START]`, `[PARSER]`, `[DONE]`, `[ERROR]`, `[CLOSE]` |

## Пример журнала

```
[PARSER] создан в потоке QThread(0x...)
[INIT] рабочий поток запущен, GUI остаётся в главном потоке
[START] разбор файла: C:/Temp/lab9_demo_60mb.txt
[PARSER] старт в потоке QThread(0x...) файл: C:/Temp/lab9_demo_60mb.txt
[PARSER] готово за 2100 мс, уникальных слов: 10
[DONE] готово: слов в файле ~12344744, топ-10 слов построен
```

## Структура проекта

```
thread-parser/
├── .gitignore
├── README.md
├── ThreadParser.pro
├── main.cpp
├── fileparser.h
├── fileparser.cpp
├── mainwindow.h
└── mainwindow.cpp
```

## Замечания

* `moveToThread()` + рабочий объект — рекомендуемый способ: `FileParser` не знает
  о GUI, весь обмен идёт сигналами.
* Соединения прогресса и результата помечены `Qt::QueuedConnection` явно: слоты
  живут в главном потоке, и Qt ставит вызовы в очередь цикла событий.
* Общий `QHash<QString,int>` защищён `QMutex`; флаг остановки — `QAtomicInt`,
  чтобы не брать мьютекс на каждой итерации.
* Остановка кооперативная: `requestStop()` ставит флаг, цикл чтения проверяет его
  между чанками; `closeEvent()` делает `quit()` + `wait(3000)`.
* `paintEvent`-подобных прямых обращений к GUI из потока нет — иначе краш.
