# SneakerShop — веб-приложение магазина кроссовок (PHP + MySQL)

Учебный проект: серверное веб-приложение на «чистом» PHP (PDO) + MySQL (phpMyAdmin / XAMPP), вёрстка на HTML + CSS.

## Запуск (XAMPP)

1. Установите XAMPP (PHP 8.1+), запустите **Apache** и **MySQL**.
2. Скопируйте папку `src` в `C:\xampp\htdocs\sneakers\` (или всю папку проекта).
3. Откройте `http://localhost/phpmyadmin` → вкладка **Импорт** → выберите `database.sql` → **Вперёд**.
   (Создастся база `sneakers_shop`, таблицы и 12 тестовых товаров.)
4. Проверьте `src/config/config.php` (по умолчанию `root` без пароля).
5. Магазин: `http://localhost/sneakers/src/index.php`
   Админка: `http://localhost/sneakers/src/admin.php`
6. Админа создайте на странице админки (форма «Регистрация админа»), секретный код — `ADMIN2026` (меняется в `config.php`).

**Библиотеки не нужны** — только встроенные расширения PHP `pdo_mysql` и `mbstring` (в XAMPP включены). Composer не нужен.

## Структура

```
database.sql            — создание БД и тестовые данные
src/
  index.php             — вход пользовательской части (роутер ?page=...)
  admin.php             — вход админ-панели (отдельная сессия SHOP_ADMIN)
  config/config.php     — настройки БД, списки брендов/категорий
  includes/             — db.php (PDO), functions.php (общие функции, валидация, CSRF)
  pages/                — главные страницы магазина (home, catalog, product, login, register, cart, likes, action, logout)
  components/           — navbar, footer, profile, product_card, sort
  admin/
    pages/              — login, products, users, edit_product, edit_user, logout
    components/         — nav, product_form, table_products
  css/style.css
```

`index.php` и `admin.php` изолированы: разные сессии, разные папки страниц и компонентов.

## Функциональные возможности

- Регистрация и вход, пароли хранятся как `password_hash` (bcrypt), проверка `password_verify`.
- Публичная часть (без входа): главная (новинки, популярные, бренды — из БД), каталог с поиском/фильтрами/сортировкой, страница товара.
- Для вошедшего пользователя: лайки, корзина, мини-профиль (ник, корзина, лайки, выход).
- Админка: регистрация/вход админа, добавление товаров (форма из 7 полей), таблица всех товаров с поиском и сортировкой, изменение и удаление; создание пользователей и администраторов, таблица пользователей с поиском, сортировкой, изменением, удалением.

## Безопасность

PDO + подготовленные запросы (SQL-инъекции), `htmlspecialchars` (XSS), CSRF-токены во всех POST-формах, белые списки для сортировки, `session_regenerate_id`, проверка роли админа на каждом запросе, валидация на клиенте (HTML5) и на сервере.

## Сценарии

1. Гость открывает главную → каталог → ищет «Nike» → открывает карточку товара.
2. Гость регистрируется → ставит лайк → выбирает размер → добавляет в корзину → смотрит корзину → выходит.
3. Админ регистрируется с секретным кодом → добавляет товар → ищет его в таблице → редактирует → удаляет.
4. Админ создаёт нового пользователя/админа, меняет данные, удаляет.

## Структура БД

- `users` (id, username, email, password_hash, role[user|admin], created_at)
- `products` (id, name, brand, category, gender, price, description, image, created_at)
- `likes` (user_id → users, product_id → products) — составной PK
- `cart` (id, user_id → users, product_id → products, size, qty) — уникально (user, product, size)

Связи с `ON DELETE CASCADE`.

## Контрольные вопросы

_Вставьте сюда вопросы из задания и свои ответы._

## Источники

- https://www.php.net/manual/ru/
- https://www.php.net/manual/ru/book.pdo.php
- https://www.php.net/manual/ru/function.password-hash.php
