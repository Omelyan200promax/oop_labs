# Лабораторная работа №3. Туристическое агентство «Крылья Беларуси»

Крупный ООП-проект на C++17: объектная модель белорусского туристического агентства «Крылья Беларуси» из Минска — каталог из 10 туров по Беларуси, Турции, Египту, России, ОАЭ и Грузии, подбор по критериям, бронирование, оплата с конвертацией валют и программой лояльности, страхование, визовая поддержка, уведомления, отзывы и отчётность.

Все демо-цены указаны в белорусских рублях (BYN), телефоны — в формате `+375`, вылет зарубежных туров — из Национального аэропорта Минск (MSQ). Внутренние туры по Беларуси идут без перелёта.

Консольный интерфейс (`app/`) отделён от предметной области (`src/`, `include/`). Домен покрыт модульными тестами на Google Test: **217 тестов**, покрытие **90.8% строк** и **95.5% функций** (`src/` + `include/`).

## Содержание

- [Сборка и запуск](#сборка-и-запуск-пошагово)
- [Запуск тестов](#запуск-тестов-пошагово)
- [Тесты с покрытием](#тесты-с-покрытием-пошагово)
- [Статический анализ](#статический-анализ-cppcheck)
- [Структура проекта](#структура-проекта)
- [Демо-каталог туров](#демо-каталог-туров)
- [Классы предметной области](#классы-предметной-области)
- [Исключения](#исключения-21)
- [Итоговая статистика](#итоговая-статистика)

## Сборка и запуск (пошагово)

Требования: **CMake ≥ 3.16** и компилятор с поддержкой **C++17** (GCC ≥ 8, Clang ≥ 7, MSVC 2019+).
Google Test при первом конфигурировании скачивается автоматически — нужен доступ в интернет. Без интернета собирайте с `-DTRAVEL_BUILD_TESTS=OFF`.

### Windows (MSYS2, окружение UCRT64)

1. Установить [MSYS2](https://www.msys2.org/) и открыть оболочку **UCRT64**.
2. Установить инструменты:

   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc \
       mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
   ```

3. Перейти в папку лабораторной:

   ```bash
   cd lab3
   ```

4. Настроить сборку:

   ```bash
   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
   ```

5. Собрать:

   ```bash
   cmake --build build
   ```

6. Запустить консольное приложение:

   ```bash
   ./build/travel_app.exe
   ```

### Linux / macOS

1. Установить инструменты, например в Debian/Ubuntu:

   ```bash
   sudo apt install g++ cmake ninja-build
   ```

2. Перейти в папку лабораторной: `cd lab3`
3. Настроить и собрать:

   ```bash
   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
   cmake --build build
   ```

4. Запустить приложение:

   ```bash
   ./build/travel_app
   ```

## Запуск тестов (пошагово)

1. Настроить сборку в режиме Debug:

   ```bash
   cd lab3
   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
   ```

2. Собрать (включая тесты):

   ```bash
   cmake --build build
   ```

3. Прогнать все 217 тестов:

   ```bash
   ctest --test-dir build --output-on-failure
   ```

   Запуск одного бинарника напрямую: `./build/travel_tests`.

## Тесты с покрытием (пошагово)

Покрытие собирается инструментированием gcov (GCC/Clang, опция `TRAVEL_COVERAGE` в `CMakeLists.txt`).

1. Установить `gcovr`:

   ```bash
   pip install gcovr          # любой платформе
   # или в MSYS2: pacman -S mingw-w64-ucrt-x86_64-gcovr
   ```

2. Настроить сборку с покрытием:

   ```bash
   cd lab3
   cmake -S . -B build -G "MinGW Makefiles" -DTRAVEL_COVERAGE=ON
   ```

3. Собрать тесты и прогнать их:

   ```bash
   cmake --build build
   ctest --test-dir build --output-on-failure
   ```

4. Посчитать покрытие и проверить порог 90%:

   ```bash
   gcovr -r . --filter "src/" --filter "include/" --txt-summary --fail-under-line 90 build
   ```

   Текущий результат: **строки 90.8%, функции 95.5%**.

5. (Необязательно) HTML-отчёт для просмотра в браузере:

   ```bash
   gcovr -r . --filter "src/" --filter "include/" \
       --html-details -o coverage.html build/
   ```

## Статический анализ (cppcheck)

```bash
cppcheck --enable=warning --suppress=objectIndex \
    --error-exitcode=1 -I include src app
```

Код проходит проверку без замечаний; та же команда используется в CI.

## Структура проекта

```text
lab3/
├── CMakeLists.txt        # сборка: travel_core (библиотека), travel_app, travel_tests
├── app/                  # консольный интерфейс, отделён от домена
│   ├── ConsoleInterface.hpp / .cpp
│   ├── DemoData.hpp / .cpp
│   └── main.cpp
├── include/              # интерфейсы предметной области
│   ├── TravelAgency.hpp  # фасад агентства: меню операций над доменом
│   ├── booking/          # бронирование, поиск туров, путёвки
│   ├── catalog/          # туры, отели, рейсы, страховки, визы, экскурсии, трансферы
│   ├── communication/    # уведомления, отзывы, отчёты
│   ├── core/             # даты, деньги, документы, геолокация, исключения
│   ├── finance/          # цены, оплаты, возвраты, конвертация валют
│   └── people/           # клиенты, агенты, гиды, программа лояльности
├── src/                  # реализации, структура повторяет include/
└── tests/                # 7 файлов Google Test, 217 тестов
```

## Демо-каталог туров

Агентство «Крылья Беларуси» работает из Минска. Цены в каталоге — за одного взрослого, в BYN; сезонный коэффициент может изменить итоговую стоимость.

| № | Тур | Направление | Ночей | Цена, BYN | Перелёт |
|---|---|---|---|---|---|
| TR-01 | Анталия: всё включено | Турция, Анталья | 7 | 2 990 | B2-101 MSQ → AYT |
| TR-02 | Хургада: дайв-парад | Египет, Хургада | 10 | 4 390 | B2-201 MSQ → HRG |
| TR-03 | Сочи: лето у моря | Россия, Сочи | 5 | 1 550 | B2-301 MSQ → AER |
| TR-04 | Анталия эконом | Турция, Анталья | 5 | 2 070 | B2-101 MSQ → AYT |
| TR-05 | Стамбул на выходные | Турция, Стамбул | 4 | 1 290 | B2-401 MSQ → IST |
| TR-06 | Дубай: город будущего | ОАЭ, Дубай | 5 | 3 890 | FZ-501 MSQ → DXB |
| TR-07 | Тбилиси: вино и горы | Грузия, Тбилиси | 6 | 1 790 | B2-601 MSQ → TBS |
| TR-08 | Брест: крепость и пуща | Беларусь, Брест | 2 | 420 | без перелёта |
| TR-09 | Нарочь: озёрный отдых | Беларусь, Нарочь | 5 | 690 | без перелёта |
| TR-10 | Гродно: Мир и Несвиж | Беларусь, Гродно | 3 | 540 | без перелёта |

В каталоге также 10 отелей, 6 авиарейсов, 10 экскурсий с гидами, два страховых тарифа белорусских компаний и промокоды `SUMMER10`, `EARLYBIRD15`, `MINSK20`.

## Классы предметной области

Формат строки: `Класс | число полей | число методов | связанные классы`.
Поля включают статические константы, методы — все объявленные функции-члены (в том числе конструкторы и операторы). Связанные классы — те, что входят в данный класс полем или параметром метода.

| Класс | Поля | Методы | Ассоциации (связанные классы) |
|---|---|---|---|
| Address | 6 | 5 | — |
| Agent | 8 | 8 | ContactInfo, Date, Money |
| Aircraft | 4 | 9 | — |
| Airline | 6 | 6 | — |
| Airport | 5 | 5 | — |
| BankAccount | 6 | 6 | Money |
| Booking | 16 | 28 | Agent, BookingParticipant, Customer, Date, Excursion, InsurancePolicy, Money, Payment, PriceCalculator, PromoCode, Tour |
| BookingManager | 2 | 11 | Agent, Booking, BookingParticipant, Customer, Date, PriceCalculator, Tour |
| BookingParticipant | 3 | 5 | Date |
| BookingStatistics | 6 | 10 | Booking, Money |
| CancellationPolicy | 8 | 6 | Date, Money |
| City | 4 | 7 | Country, GeoPoint |
| ConsoleInterface | 2 | 30 | TravelAgency |
| ContactInfo | 5 | 6 | — |
| Country | 4 | 6 | — |
| CreditCard | 9 | 8 | Date, Money |
| CurrencyConverter | 3 | 5 | Money |
| Customer | 5 | 10 | ContactInfo, Country, Date, LoyaltyAccount, Money, Passport |
| Date | 5 | 18 | — |
| DateRange | 2 | 8 | Date |
| EmailNotification | 4 | 4 | — |
| Excursion | 11 | 12 | City, Date, Guide, Money |
| Flight | 17 | 12 | Aircraft, Airline, Airport, Date, Money, Seat |
| GeoPoint | 4 | 5 | — |
| Guide | 6 | 8 | ContactInfo, Date, Money |
| Hotel | 10 | 14 | Address, Room |
| Insurance | 11 | 8 | Date, Money |
| InsurancePolicy | 6 | 8 | Date, Insurance, Money |
| Invoice | 6 | 8 | Date, InvoiceItem, Money |
| InvoiceItem | 2 | 4 | Money |
| Itinerary | 2 | 8 | RouteStop |
| LoyaltyAccount | 12 | 9 | Money |
| MealPlan | 3 | 5 | Money |
| Money | 4 | 16 | — |
| NotificationService | 6 | 6 | Booking, Customer, NotificationTemplate, PromoCode |
| NotificationTemplate | 3 | 5 | — |
| Passport | 7 | 8 | Date |
| Payment | 7 | 10 | Date, Money |
| PaymentProcessor | 5 | 8 | BankAccount, CreditCard, Date, Money, Payment, PaymentTransaction |
| PaymentTransaction | 6 | 4 | Date, Money |
| Person | 5 | 7 | ContactInfo, Date |
| PriceCalculator | 4 | 5 | Customer, Date, Money, PromoCode, SeasonPricing, Tour |
| PromoCode | 8 | 7 | Date |
| Refund | 5 | 5 | Date, Money |
| ReportGenerator | 0 | 5 | BookingStatistics |
| Review | 10 | 9 | Date |
| Room | 6 | 11 | Money |
| RouteStop | 4 | 6 | City, Date |
| SearchFilter | 11 | 9 | DateRange, Money, Tour |
| SeasonPricing | 3 | 5 | — |
| Seat | 4 | 9 | — |
| SmsNotification | 3 | 3 | — |
| Tour | 17 | 28 | CancellationPolicy, City, Date, Excursion, Flight, Hotel, Itinerary, MealPlan, Money, SearchFilter, Transfer |
| TourSearchEngine | 2 | 4 | SearchFilter, Tour |
| Transfer | 8 | 7 | Address, Money |
| TravelAgency | 26 | 40 | Address, Agent, Aircraft, Airline, Airport, BookingManager, BookingParticipant, BookingStatistics, City, ContactInfo, CreditCard, CurrencyConverter, Customer, Date, Excursion, Flight, Guide, Hotel, Insurance, Itinerary, MealPlan, Money, NotificationService, NotificationTemplate, Passport, PaymentProcessor, PriceCalculator, PromoCode, ReportGenerator, Review, SearchFilter, SeasonPricing, Tour, TourSearchEngine, TravelVoucher, VisaApplication |
| TravelVoucher | 6 | 6 | Booking, Date |
| VisaApplication | 7 | 11 | Date |

## Исключения (21)

Все исключения наследуются от общего предка `TravelException` (`include/core/Exceptions.hpp`).

- **Общие ошибки данных**: InvalidDateException, InvalidTourDataException, InvalidCustomerDataException, InvalidBookingDataException
- **Поиск сущностей**: TourNotFoundException, BookingNotFoundException, CustomerNotFoundException
- **Доступность ресурсов**: TourNotAvailableException, RoomNotAvailableException, FlightNotAvailableException, SeatNotAvailableException, ExcursionFullException, TransferFullException
- **Оплата и возвраты**: PaymentFailedException, InsufficientFundsException, InvalidCardDataException, RefundNotAllowedException
- **Финансовые операции**: CurrencyConversionException, InvalidPromoCodeException
- **Обратная связь**: InvalidReviewDataException

## Итоговая статистика

| Показатель | Значение | Требование |
|---|---|---|
| Классов (без исключений) | 58 | ≥ 50 |
| Полей (суммарно) | 370 | ≥ 150 |
| Поведений (содержательных методов) | 342 | ≥ 100 |
| Ассоциаций между классами | 155 | ≥ 30 |
| Собственных классов исключений | 21 | ≥ 12 |
| Тестов Google Test | 217 | — |
| Покрытие строк (src/ + include/) | 90.8% | > 90% |
| Покрытие функций (src/ + include/) | 95.5% | — |

Всего объявлено функций-членов (включая конструкторы, операторы и геттеры): 536.
