# lab2 — Книжный склад (ООП, C++17)

Объектная модель предметной области «Книжный склад»: каталог книг, клиенты и сотрудники, заказы с оплатой, отгрузкой, доставкой и возвратами, физическая структура склада (секции, стеллажи, полки, коробки, паллеты) и инвентаризация.

## Сборка и запуск

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug
cmake --build build
.\build\lab2_cli.exe      # консольное меню
ctest --test-dir build --output-on-failure   # тесты
```

## Структура

- `include/lab2/`, `src/` — библиотека классов, пакеты `core`, `common`, `people`, `orders`, `warehouse`, `exceptions`;
- `app/` — консольное меню (клиент, сотрудники, склад);
- `tests/` — unit-тесты (GoogleTest), по одному файлу на класс.

## Классы

Формат строки: `Класс | число полей | число методов | связанные классы`. Методы считаются без конструкторов. Ассоциации — классы проекта, входящие в данный как поля или как параметры и возвращаемые значения методов; для наследников первым указан базовый класс.

| Класс | Поля | Методы | Ассоциации (связанные классы) |
|---|---|---|---|
| Accountant | 1 | 2 | Employee |
| Address | 2 | 1 | — |
| AuditLog | 1 | 2 | LogEntry |
| Auditor | 0 | 2 | Employee |
| Author | 5 | 3 | — |
| Book | 14 | 16 | Author, Category, CoverType, CustomDate, Dimensions, Genre, Language, Price, Publisher, Rating, Review |
| Box | 5 | 7 | — |
| Category | 2 | 1 | — |
| ContactInfo | 2 | 1 | — |
| Courier | 1 | 2 | Employee |
| CoverType | 2 | 1 | — |
| CustomDate | 3 | 6 | — |
| Customer | 7 | 14 | Address, ContactInfo, Notification |
| Delivery | 3 | 3 | Address, Order |
| Dimensions | 3 | 3 | — |
| Discount | 2 | 1 | — |
| Editor | 1 | 2 | Employee |
| Employee | 4 | 4 | Role |
| Equipment | 2 | 3 | — |
| Genre | 2 | 2 | — |
| InventoryCheck | 2 | 2 | CustomDate |
| Invoice | 3 | 2 | Order |
| Language | 2 | 1 | — |
| LogEntry | 1 | 1 | — |
| Manager | 1 | 3 | Employee |
| Notification | 2 | 3 | — |
| Order | 5 | 9 | Book, CustomDate, Customer |
| Pallet | 2 | 2 | Box |
| Payment | 4 | 2 | Customer, Price |
| Penalty | 2 | 1 | Price |
| Price | 2 | 3 | — |
| Publisher | 2 | 1 | — |
| Rack | 2 | 7 | Shelf |
| Rating | 2 | 2 | — |
| Refund | 2 | 2 | Price, ReturnRequest |
| Report | 2 | 3 | — |
| ReturnRequest | 3 | 2 | Order |
| Review | 2 | 2 | — |
| Role | 2 | 3 | — |
| Section | 4 | 8 | Rack, WarehouseZone |
| Shelf | 4 | 8 | Box |
| Shipment | 2 | 1 | Order, Warehouse |
| Status | 1 | 1 | — |
| Storekeeper | 1 | 2 | Employee |
| Supplier | 2 | 1 | Book, ContactInfo |
| SupplyContract | 3 | 3 | CustomDate, Supplier |
| SystemUser | 2 | 1 | Role |
| Warehouse | 5 | 6 | Address, ContactInfo, Section |
| WarehouseMetrics | 2 | 3 | — |
| WarehouseZone | 2 | 2 | — |
| Exceptions | 0 | 0 | WarehouseException и 11 производных (см. ниже) |

### Исключения (12)

Базовое `WarehouseException` наследуется от `std::runtime_error`; остальные 11 наследуются от него.

- WarehouseException
- AccessDeniedException
- BookNotFoundException
- CapacityExceededException
- DeliveryFailedException
- InvalidBookDataException
- InvalidDimensionsException
- InvalidOrderException
- InvalidPaymentException
- InventoryMismatchException
- OutOfStockException
- SupplierNotFoundException

### Итоговая статистика

| Показатель | Значение |
|---|---|
| Классы | 62 (из них исключений 12) |
| Поля | 133 |
| Методы (без конструкторов) | 163 |
| из них содержательных (без геттеров и is-проверок) | 77 |
| Ассоциации (поле или параметр) | 44 |
| Наследования | 6 (от Employee) + 11 исключений |
| Исключения | 12 |