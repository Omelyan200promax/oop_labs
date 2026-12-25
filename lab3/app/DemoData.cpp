#include "DemoData.hpp"

#include "catalog/AirTransport.hpp"
#include "core/GeoLocation.hpp"
#include "TravelAgency.hpp"

namespace travel {

namespace {

// Аэропорты демо-направлений, аэропорт вылета у всех зарубежных туров один
const Airport MSQ_AIRPORT("MSQ", "Национальный аэропорт Минск", "Минск", 1);
const Airport AYT_AIRPORT("AYT", "Анталья", "Анталья", 2);
const Airport IST_AIRPORT("IST", "Стамбул", "Стамбул", 2);
const Airport HRG_AIRPORT("HRG", "Хургада", "Хургада", 1);
const Airport AER_AIRPORT("AER", "Сочи", "Сочи", 2);
const Airport DXB_AIRPORT("DXB", "Дубай", "Дубай", 3);
const Airport TBS_AIRPORT("TBS", "Тбилиси", "Тбилиси", 1);

// Наборы указателей, которые передаются между функциями сборки демо-данных
struct DemoHotels {
    Hotel* antalyaLuxury;
    Hotel* antalyaEconomy;
    Hotel* hurghada;
    Hotel* sochi;
    Hotel* istanbul;
    Hotel* dubai;
    Hotel* tbilisi;
    Hotel* brest;
    Hotel* naroch;
    Hotel* grodno;
};

struct DemoFlights {
    Flight* antalya;
    Flight* hurghada;
    Flight* sochi;
    Flight* istanbul;
    Flight* dubai;
    Flight* tbilisi;
};

void registerNotificationTemplates(TravelAgency& agency) {
    agency.registerNotificationTemplate(NotificationTemplate(
        NotificationService::BOOKING_CONFIRMED_CODE, "Бронирование подтверждено",
        "Уважаемый {name}, ваше бронирование подтверждено."));
    agency.registerNotificationTemplate(
        NotificationTemplate(NotificationService::PAYMENT_RECEIVED_CODE, "Оплата получена",
                            "Уважаемый {name}, благодарим за оплату поездки."));
    agency.registerNotificationTemplate(NotificationTemplate(
        NotificationService::REFUND_ISSUED_CODE, "Возврат оформлен",
        "Уважаемый {name}, возврат по вашей поездке оформлен."));
    agency.registerNotificationTemplate(NotificationTemplate(
        NotificationService::PROMO_ANNOUNCEMENT_CODE, "Горящая акция",
        "Уважаемый {name}, для вас открыт новый промокод."));
}

DemoHotels buildHotels(TravelAgency& agency) {
    DemoHotels hotels;
    hotels.antalyaLuxury = agency.addHotel("Sunrise Palace", 5,
                                           Address("Турция", "Анталья", "улица Актуал", "24", "",
                                                   "07160"));
    hotels.antalyaLuxury->addRoom(Room("101", RoomType::Standard, 2, Money(25000, "BYN"),
                                       {"кондиционер", "балкон", "Wi-Fi"}));
    hotels.antalyaLuxury->addRoom(Room("102", RoomType::Standard, 2, Money(26000, "BYN"),
                                       {"кондиционер", "Wi-Fi"}));
    hotels.antalyaLuxury->addRoom(Room("201", RoomType::Deluxe, 3, Money(39000, "BYN"),
                                       {"кондиционер", "балкон", "вид на море", "Wi-Fi"}));
    hotels.antalyaLuxury->addRoom(Room("301", RoomType::Suite, 3, Money(56000, "BYN"),
                                       {"кондиционер", "терраса", "вид на море", "мини-бар"}));

    hotels.antalyaEconomy = agency.addHotel("Coral Bay Resort", 4,
                                            Address("Турция", "Анталья", "бульвар Кемалиссии",
                                                    "9", "", "07070"));
    hotels.antalyaEconomy->addRoom(Room("11", RoomType::Standard, 2, Money(18000, "BYN"),
                                        {"кондиционер", "Wi-Fi"}));
    hotels.antalyaEconomy->addRoom(Room("12", RoomType::FamilyRoom, 4, Money(29000, "BYN"),
                                        {"кондиционер", "две спальни", "Wi-Fi"}));

    hotels.hurghada = agency.addHotel("Red Sea Pearl", 5,
                                      Address("Египет", "Хургада", "проспект Корниш", "31", "",
                                              "84511"));
    hotels.hurghada->addRoom(Room("205", RoomType::Standard, 2, Money(23000, "BYN"),
                                  {"кондиционер", "вид на море", "Wi-Fi"}));
    hotels.hurghada->addRoom(Room("306", RoomType::Suite, 4, Money(48000, "BYN"),
                                  {"кондиционер", "джакузи", "вид на море", "Wi-Fi"}));

    hotels.sochi = agency.addHotel("Черноморская жемчужина", 3,
                                   Address("Россия", "Сочи", "улица Черноморская", "3", "12",
                                           "354000"));
    hotels.sochi->addRoom(Room("407", RoomType::Standard, 2, Money(14000, "BYN"),
                               {"балкон", "Wi-Fi"}));
    hotels.sochi->addRoom(Room("508", RoomType::FamilyRoom, 4, Money(24000, "BYN"),
                               {"кондиционер", "кухня", "Wi-Fi"}));

    hotels.istanbul = agency.addHotel("Istanbul Old City", 4,
                                      Address("Турция", "Стамбул", "улица Акбиюк", "12", "",
                                              "34122"));
    hotels.istanbul->addRoom(Room("101", RoomType::Standard, 2, Money(21000, "BYN"),
                                  {"кондиционер", "Wi-Fi", "вид на Босфор"}));
    hotels.istanbul->addRoom(Room("102", RoomType::Deluxe, 2, Money(33000, "BYN"),
                                  {"кондиционер", "балкон", "вид на Босфор", "Wi-Fi"}));

    hotels.dubai = agency.addHotel("Desert Rose Resort", 4,
                                   Address("ОАЭ", "Дубай", "улица Аль-Мумайз", "17", "", ""));
    hotels.dubai->addRoom(Room("101", RoomType::Standard, 2, Money(42000, "BYN"),
                               {"кондиционер", "Wi-Fi", "вид на город"}));
    hotels.dubai->addRoom(Room("201", RoomType::Deluxe, 3, Money(68000, "BYN"),
                               {"кондиционер", "гостиная", "вид на море", "Wi-Fi"}));

    hotels.tbilisi = agency.addHotel("Tbilisi Gate Hotel", 4,
                                     Address("Грузия", "Тбилиси", "улица Леселидзе", "8", "",
                                             "0105"));
    hotels.tbilisi->addRoom(Room("101", RoomType::Standard, 2, Money(16000, "BYN"),
                                 {"кондиционер", "Wi-Fi", "балкон"}));
    hotels.tbilisi->addRoom(Room("102", RoomType::Deluxe, 2, Money(26000, "BYN"),
                                 {"кондиционер", "Wi-Fi", "вид на крепость Нарикала"}));

    hotels.brest = agency.addHotel("Брестский дворик", 3,
                                   Address("Беларусь", "Брест", "улица Советская", "21", "",
                                           "224000"));
    hotels.brest->addRoom(Room("1", RoomType::Standard, 2, Money(9000, "BYN"),
                               {"Wi-Fi", "завтрак"}));
    hotels.brest->addRoom(Room("2", RoomType::FamilyRoom, 4, Money(15000, "BYN"),
                               {"Wi-Fi", "две комнаты", "кухня"}));

    hotels.naroch = agency.addHotel("Нарочанский берег", 4,
                                    Address("Беларусь", "Нарочь", "улица Курортная", "7", "",
                                            "222366"));
    hotels.naroch->addRoom(Room("101", RoomType::Standard, 2, Money(11000, "BYN"),
                                {"Wi-Fi", "вид на озеро"}));
    hotels.naroch->addRoom(Room("102", RoomType::FamilyRoom, 4, Money(19000, "BYN"),
                                {"Wi-Fi", "вид на озеро", "кухня"}));

    hotels.grodno = agency.addHotel("Гродно Плаза", 4,
                                    Address("Беларусь", "Гродно", "улица Большая Троицкая", "18",
                                            "", "230005"));
    hotels.grodno->addRoom(Room("101", RoomType::Standard, 2, Money(13000, "BYN"),
                                {"Wi-Fi", "кондиционер"}));
    hotels.grodno->addRoom(Room("102", RoomType::Deluxe, 2, Money(21000, "BYN"),
                                {"Wi-Fi", "кондиционер", "вид на Немигу"}));
    return hotels;
}

DemoFlights buildFlights(TravelAgency& agency) {
    const Airline belavia("Белавиа", "B2", 86.5, 18);
    const Airline flydubai("flydubai", "FZ", 84.0, 60);
    const Aircraft boeing737("Boeing 737-800", "EW-437PA", 3, 25);
    const Aircraft embraer195("Embraer E195", "EW-400PO", 2, 18);

    DemoFlights flights;
    flights.antalya = agency.addFlight("B2-101", belavia, boeing737, &MSQ_AIRPORT,
                                       &AYT_AIRPORT, Date(2027, 6, 5), 7, Date(2027, 6, 5), 10,
                                       Money(62000, "BYN"), 20);
    flights.hurghada = agency.addFlight("B2-201", belavia, boeing737, &MSQ_AIRPORT,
                                        &HRG_AIRPORT, Date(2027, 6, 12), 22, Date(2027, 6, 13), 3,
                                        Money(78000, "BYN"), 23);
    flights.sochi = agency.addFlight("B2-301", belavia, embraer195, &MSQ_AIRPORT,
                                     &AER_AIRPORT, Date(2027, 7, 1), 9, Date(2027, 7, 1), 13,
                                     Money(32000, "BYN"), 20);
    flights.istanbul = agency.addFlight("B2-401", belavia, boeing737, &MSQ_AIRPORT,
                                        &IST_AIRPORT, Date(2027, 5, 21), 8, Date(2027, 5, 21), 11,
                                        Money(38000, "BYN"), 20);
    flights.dubai = agency.addFlight("FZ-501", flydubai, boeing737, &MSQ_AIRPORT,
                                     &DXB_AIRPORT, Date(2027, 9, 10), 12, Date(2027, 9, 10), 19,
                                     Money(98000, "BYN"), 25);
    flights.tbilisi = agency.addFlight("B2-601", belavia, embraer195, &MSQ_AIRPORT,
                                       &TBS_AIRPORT, Date(2027, 6, 20), 10, Date(2027, 6, 20), 14,
                                       Money(42000, "BYN"), 20);
    return flights;
}

void buildExcursions(TravelAgency& agency, const City& antalya, const City& hurghada,
                     const City& sochi, const City& istanbul, const City& dubai,
                     const City& tbilisi, const City& brest, const City& naroch,
                     const City& grodno) {
    const ContactInfo ahmetContact("ahmet.yilmaz@travelguide.tr", "+90 555 123 45 67");
    Guide* ahmet = agency.addGuide("Ахмет", "Йылмаз", Date(1985, 4, 12), ahmetContact,
                                   {"турецкий", "английский", "русский"}, 8, Money(15000, "BYN"));
    const ContactInfo emreContact("emre.demir@travelguide.tr", "+90 555 987 65 43");
    Guide* emre = agency.addGuide("Эмре", "Демир", Date(1991, 8, 2), emreContact,
                                  {"турецкий", "английский", "русский"}, 4, Money(13000, "BYN"));
    const ContactInfo olgaContact("olga.sokolova@travelguide.by", "+375 29 555 11 22");
    Guide* olga = agency.addGuide("Ольга", "Соколова", Date(1990, 9, 30), olgaContact,
                                  {"русский", "английский"}, 5, Money(12000, "BYN"));
    const ContactInfo giorgiContact("giorgi.kharadze@travelguide.ge", "+995 555 123 456");
    Guide* giorgi = agency.addGuide("Гиорги", "Кавтарадзе", Date(1987, 1, 19), giorgiContact,
                                    {"грузинский", "русский", "английский"}, 6,
                                    Money(14000, "BYN"));
    const ContactInfo ninaContact("nina.lis@travelguide.by", "+375 29 777 55 44");
    Guide* nina = agency.addGuide("Нина", "Лис", Date(1994, 3, 8), ninaContact,
                                  {"белорусский", "русский", "английский"}, 7,
                                  Money(10000, "BYN"));
    const ContactInfo mohammedContact("mohammed.ali@travelguide.eg", "+20 100 123 4567");
    Guide* mohammed = agency.addGuide("Мохаммед", "Али", Date(1986, 11, 25), mohammedContact,
                                      {"арабский", "русский", "английский"}, 10,
                                      Money(13000, "BYN"));
    const ContactInfo rashidContact("rashid.almansouri@travelguide.ae", "+971 50 123 4567");
    Guide* rashid = agency.addGuide("Рашид", "Аль-Мансури", Date(1989, 6, 14), rashidContact,
                                    {"арабский", "английский", "русский"}, 9,
                                    Money(15000, "BYN"));

    agency.addExcursion("Памуккале из Антальи", antalya, ahmet, Date(2027, 6, 7), 10,
                        Money(18000, "BYN"), 15, "Белые травертины и античный Иераполис.");
    agency.addExcursion("Яхт-тур на острова", antalya, ahmet, Date(2027, 6, 8), 6,
                        Money(12000, "BYN"), 12, "Купание в море и обед на борту.");
    agency.addExcursion("Коралловые рифы", hurghada, mohammed, Date(2027, 6, 15), 5,
                        Money(16000, "BYN"), 20, "Снорклинг на рифах с инструктором.");
    agency.addExcursion("Роза Хутор и Красная Поляна", sochi, olga, Date(2027, 7, 3), 8,
                        Money(14000, "BYN"), 10, "Канатные дороги и панорамы Кавказа.");
    agency.addExcursion("Босфор и Голубая мечеть", istanbul, emre, Date(2027, 5, 23), 6,
                        Money(11000, "BYN"), 18, "Морская прогулка и исторический центр.");
    agency.addExcursion("Сафари на джипах", dubai, rashid, Date(2027, 9, 12), 8,
                        Money(22000, "BYN"), 12, "Пустыня, барханы и ужин в лагере.");
    agency.addExcursion("Мцхета и винодельня", tbilisi, giorgi, Date(2027, 6, 22), 7,
                        Money(13000, "BYN"), 14, "Древняя столица и дегустация вин.");
    agency.addExcursion("Брестская крепость и Белавежа пуща", brest, nina, Date(2027, 5, 15), 8,
                        Money(9000, "BYN"), 20, "Мемориал и вековой лес с зубрами.");
    agency.addExcursion("Озёра Нарочанского края", naroch, nina, Date(2027, 6, 10), 6,
                        Money(6000, "BYN"), 16, "Прогулка по берегу и экотропа.");
    agency.addExcursion("Мирский замок и Несвиж", grodno, nina, Date(2027, 5, 21), 9,
                        Money(10000, "BYN"), 15, "Два замка из списка ЮНЕСКО.");
}

void buildAntalyaTours(TravelAgency& agency, const DemoHotels& hotels, const DemoFlights& flights,
                       const City& antalya) {
    Itinerary antalyaRoute("Отдых у моря");
    antalyaRoute.addStop(RouteStop(antalya, Date(2027, 6, 5), Date(2027, 6, 12),
                                   "пляжный отдых и экскурсии"));
    const MealPlan allInclusive(MealType::AllInclusive, Money(5500, "BYN"), true);
    Tour* antalyaTour =
        agency.addTour("TR-01", "Анталия: всё включено", antalya, Date(2027, 6, 5), 7,
                       Money(299000, "BYN"), 16, hotels.antalyaLuxury, flights.antalya,
                       antalyaRoute, allInclusive);
    antalyaTour->addTransfer(Transfer(TransferType::Group,
                                      Address("Турция", "Анталья", "аэропорт AYT", "", "", ""),
                                      Address("Турция", "Анталья", "улица Актуал", "24", "", "07160"),
                                      "Mercedes Sprinter", Money(1000, "BYN"), 18));
}

void buildAntalyaEconomyTour(TravelAgency& agency, const DemoHotels& hotels,
                              const DemoFlights& flights, const City& antalya) {
    Itinerary economyRoute("Экономный уикенд");
    economyRoute.addStop(RouteStop(antalya, Date(2027, 6, 5), Date(2027, 6, 10),
                                   "спокойный отдых у моря"));
    const MealPlan noMeals(MealType::NoMeals, Money(0, "BYN"), true);
    agency.addTour("TR-04", "Анталия эконом", antalya, Date(2027, 6, 5), 5, Money(207000, "BYN"),
                   25, hotels.antalyaEconomy, flights.antalya, economyRoute, noMeals);
}

void buildDistantTours(TravelAgency& agency, const DemoHotels& hotels, const DemoFlights& flights,
                       const City& hurghada, const City& sochi) {
    Itinerary hurghadaRoute("Дайв-программа");
    hurghadaRoute.addStop(RouteStop(hurghada, Date(2027, 6, 12), Date(2027, 6, 22),
                                     "обучение дайвингу и рифы"));
    const MealPlan halfBoard(MealType::HalfBoard, Money(3500, "BYN"), true);
    agency.addTour("TR-02", "Хургада: дайв-парад", hurghada, Date(2027, 6, 12), 10,
                   Money(439000, "BYN"), 12, hotels.hurghada, flights.hurghada, hurghadaRoute,
                   halfBoard);

    Itinerary sochiRoute("Лето у моря");
    sochiRoute.addStop(RouteStop(sochi, Date(2027, 7, 1), Date(2027, 7, 6),
                                 "пляж, горы и Красная Поляна"));
    const MealPlan breakfast(MealType::Breakfast, Money(1500, "BYN"), true);
    agency.addTour("TR-03", "Сочи: лето у моря", sochi, Date(2027, 7, 1), 5, Money(155000, "BYN"),
                   20, hotels.sochi, flights.sochi, sochiRoute, breakfast);
}

void buildCityTours(TravelAgency& agency, const DemoHotels& hotels, const DemoFlights& flights,
                    const City& istanbul, const City& dubai, const City& tbilisi) {
    Itinerary istanbulRoute("Выходные в Стамбуле");
    istanbulRoute.addStop(RouteStop(istanbul, Date(2027, 5, 21), Date(2027, 5, 25),
                                    "исторический центр и Босфор"));
    const MealPlan istanbulBreakfast(MealType::Breakfast, Money(2000, "BYN"), true);
    Tour* istanbulTour =
        agency.addTour("TR-05", "Стамбул на выходные", istanbul, Date(2027, 5, 21), 4,
                       Money(129000, "BYN"), 18, hotels.istanbul, flights.istanbul,
                       istanbulRoute, istanbulBreakfast);
    istanbulTour->addTransfer(Transfer(TransferType::Group,
                                       Address("Турция", "Стамбул", "аэропорт IST", "", "", ""),
                                       Address("Турция", "Стамбул", "улица Акбиюк", "12", "",
                                               "34122"),
                                       "Mercedes Sprinter", Money(1000, "BYN"), 18));

    Itinerary dubaiRoute("Город будущего");
    dubaiRoute.addStop(RouteStop(dubai, Date(2027, 9, 10), Date(2027, 9, 15),
                                 "небоскрёбы, пустыня и пляжи"));
    const MealPlan dubaiBreakfast(MealType::Breakfast, Money(4000, "BYN"), true);
    Tour* dubaiTour =
        agency.addTour("TR-06", "Дубай: город будущего", dubai, Date(2027, 9, 10), 5,
                       Money(389000, "BYN"), 14, hotels.dubai, flights.dubai, dubaiRoute,
                       dubaiBreakfast);
    dubaiTour->addTransfer(Transfer(TransferType::Private,
                                    Address("ОАЭ", "Дубай", "аэропорт DXB", "", "", ""),
                                    Address("ОАЭ", "Дубай", "улица Аль-Мумайз", "17", "", ""),
                                    "Toyota Camry", Money(3000, "BYN"), 3));

    Itinerary tbilisiRoute("Вино и горы");
    tbilisiRoute.addStop(RouteStop(tbilisi, Date(2027, 6, 20), Date(2027, 6, 26),
                                   "старый город, Мцхета и Кавказ"));
    const MealPlan tbilisiBreakfast(MealType::Breakfast, Money(1800, "BYN"), true);
    Tour* tbilisiTour =
        agency.addTour("TR-07", "Тбилиси: вино и горы", tbilisi, Date(2027, 6, 20), 6,
                       Money(179000, "BYN"), 16, hotels.tbilisi, flights.tbilisi, tbilisiRoute,
                       tbilisiBreakfast);
    tbilisiTour->addTransfer(Transfer(TransferType::Group,
                                      Address("Грузия", "Тбилиси", "аэропорт TBS", "", "", ""),
                                      Address("Грузия", "Тбилиси", "улица Леселидзе", "8", "",
                                              "0105"),
                                      "Mercedes Sprinter", Money(1000, "BYN"), 18));
}

void buildBelarusTours(TravelAgency& agency, const DemoHotels& hotels, const City& brest,
                       const City& naroch, const City& grodno) {
    Itinerary brestRoute("Крепость и пуща");
    brestRoute.addStop(RouteStop(brest, Date(2027, 5, 14), Date(2027, 5, 16),
                                 "Брестская крепость и Белавежа пуща"));
    const MealPlan brestBreakfast(MealType::Breakfast, Money(1200, "BYN"), true);
    agency.addTour("TR-08", "Брест: крепость и пуща", brest, Date(2027, 5, 14), 2,
                   Money(42000, "BYN"), 20, hotels.brest, nullptr, brestRoute,
                   brestBreakfast);

    Itinerary narochRoute("Озёрный отдых");
    narochRoute.addStop(RouteStop(naroch, Date(2027, 6, 10), Date(2027, 6, 15),
                                  "пляж, велосипеды и экотропы"));
    const MealPlan narochHalfBoard(MealType::HalfBoard, Money(2500, "BYN"), true);
    agency.addTour("TR-09", "Нарочь: озёрный отдых", naroch, Date(2027, 6, 10), 5,
                   Money(69000, "BYN"), 24, hotels.naroch, nullptr, narochRoute,
                   narochHalfBoard);

    Itinerary grodnoRoute("Мир и Несвиж");
    grodnoRoute.addStop(RouteStop(grodno, Date(2027, 5, 21), Date(2027, 5, 24),
                                  "замки, старый город и Неман"));
    const MealPlan grodnoBreakfast(MealType::Breakfast, Money(1200, "BYN"), true);
    agency.addTour("TR-10", "Гродно: Мир и Несвиж", grodno, Date(2027, 5, 21), 3,
                   Money(54000, "BYN"), 18, hotels.grodno, nullptr, grodnoRoute,
                   grodnoBreakfast);
}

void hireStaff(TravelAgency& agency) {
    const ContactInfo agentContact("d.leshchenko@krylya.by", "+375 29 111 22 33");
    agency.hireAgent("Дарья", "Лещенко", Date(1990, 7, 25), agentContact, "AG-001",
                     Date(2019, 4, 1), 7);
}

void buildInsurances(TravelAgency& agency) {
    agency.addInsurance("Белгосстрах — Путешественник", Money(3000000, "BYN"),
                        Money(1200, "BYN"), true, true, false);
    agency.addInsurance("Приорлайф — Максимум", Money(5000000, "BYN"), Money(1800, "BYN"), true,
                        true, true);
}

void registerPromoCodes(TravelAgency& agency) {
    agency.addPromoCode(PromoCode("SUMMER10", 10, Date(2026, 1, 1), Date(2027, 8, 31), 50));
    agency.addPromoCode(PromoCode("EARLYBIRD15", 15, Date(2026, 1, 1), Date(2027, 3, 1), 30));
    agency.addPromoCode(PromoCode("MINSK20", 20, Date(2026, 1, 1), Date(2027, 12, 31), 100));
    agency.addPromoCode(PromoCode("NEWYEAR2025", 20, Date(2025, 1, 1), Date(2025, 12, 31), 100));
}

void registerDemoCustomers(TravelAgency& agency) {
    const ContactInfo alexanderContact("a.kovalenko@tut.by", "+375 29 123 45 67");
    agency.registerCustomer("Александр", "Коваленко", Date(1988, 3, 15), alexanderContact,
                            Passport("MP1234567", "Александр Коваленко", "Беларусь",
                                     Date(2020, 6, 1), Date(2035, 6, 1)),
                            Date::today());

    const ContactInfo elenaContact("e.savitskaya@gmail.com", "+375 33 555 44 33");
    agency.registerCustomer("Елена", "Савицкая", Date(1992, 11, 2), elenaContact,
                            Passport("MP7654321", "Елена Савицкая", "Беларусь",
                                     Date(2016, 5, 20), Date(2030, 6, 30)),
                            Date::today());
}

}

TravelAgency buildDemoAgency() {
    TravelAgency agency("Крылья Беларуси");

    const Country belarus("Беларусь", "BY", "BYN", {"Беларусь"});
    const Country turkey("Турция", "TR", "TRY", {"Беларусь", "Россия", "Казахстан"});
    const Country egypt("Египет", "EG", "EGP", {});
    const Country russia("Россия", "RU", "RUB", {"Беларусь", "Россия", "Казахстан"});
    const Country uae("ОАЭ", "AE", "AED", {});
    const Country georgia("Грузия", "GE", "GEL", {"Беларусь", "Россия", "Казахстан"});

    const City antalya("Анталья", turkey, GeoPoint(36.90, 30.71), "AYT");
    const City hurghada("Хургада", egypt, GeoPoint(27.26, 33.81), "HRG");
    const City sochi("Сочи", russia, GeoPoint(43.60, 39.73), "AER");
    const City istanbul("Стамбул", turkey, GeoPoint(41.01, 28.98), "IST");
    const City dubai("Дубай", uae, GeoPoint(25.20, 55.27), "DXB");
    const City tbilisi("Тбилиси", georgia, GeoPoint(41.72, 44.79), "TBS");
    const City brest("Брест", belarus, GeoPoint(52.09, 23.70), "BQT");
    const City naroch("Нарочь", belarus, GeoPoint(54.78, 26.75), "MSQ");
    const City grodno("Гродно", belarus, GeoPoint(53.68, 23.83), "GNA");

    registerNotificationTemplates(agency);
    const DemoHotels hotels = buildHotels(agency);
    const DemoFlights flights = buildFlights(agency);
    buildExcursions(agency, antalya, hurghada, sochi, istanbul, dubai, tbilisi, brest, naroch,
                    grodno);
    buildAntalyaTours(agency, hotels, flights, antalya);
    buildDistantTours(agency, hotels, flights, hurghada, sochi);
    buildAntalyaEconomyTour(agency, hotels, flights, antalya);
    buildCityTours(agency, hotels, flights, istanbul, dubai, tbilisi);
    buildBelarusTours(agency, hotels, brest, naroch, grodno);
    hireStaff(agency);
    buildInsurances(agency);
    registerPromoCodes(agency);
    registerDemoCustomers(agency);
    return agency;
}

}
