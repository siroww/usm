<?php
/** Экранирует строку для безопасного вывода в HTML (защита от XSS). */
function e(mixed $v): string
{
    return htmlspecialchars((string)$v, ENT_QUOTES, 'UTF-8');
}

/** Перенаправляет на указанный адрес и завершает скрипт. */
function redirect(string $url): never
{
    header('Location: ' . $url);
    exit;
}

/** Возвращает CSRF-токен текущей сессии. */
function csrf_token(): string
{
    if (empty($_SESSION['csrf'])) {
        $_SESSION['csrf'] = bin2hex(random_bytes(32));
    }
    return $_SESSION['csrf'];
}

/** Скрытое поле с CSRF-токеном для вставки в форму. */
function csrf_field(): string
{
    return '<input type="hidden" name="csrf" value="' . e(csrf_token()) . '">';
}

/** Проверяет CSRF-токен POST-запроса, при ошибке останавливает работу. */
function csrf_check(): void
{
    if (!hash_equals($_SESSION['csrf'] ?? '', $_POST['csrf'] ?? '')) {
        http_response_code(403);
        exit('Ошибка безопасности (CSRF). Обновите страницу.');
    }
}

/** Сохраняет одноразовое сообщение пользователю ($type: ok | err). */
function flash_set(string $msg, string $type = 'ok'): void
{
    $_SESSION['flash'] = [$msg, $type];
}

/** Выводит и удаляет одноразовое сообщение. */
function flash_show(): void
{
    if (!empty($_SESSION['flash'])) {
        [$msg, $type] = $_SESSION['flash'];
        unset($_SESSION['flash']);
        echo '<div class="flash ' . e($type) . '">' . e($msg) . '</div>';
    }
}

/** Форматирует цену. */
function price(float|string $p): string
{
    return number_format((float)$p, 2, '.', ' ') . ' $';
}

/**
 * Безопасно формирует ORDER BY: колонка берётся только из белого списка.
 *
 * @param array $allowed допустимые колонки
 */
function order_by(array $allowed, string $default): string
{
    $col = in_array($_GET['sort'] ?? '', $allowed, true) ? $_GET['sort'] : $default;
    $dir = (($_GET['dir'] ?? 'asc') === 'desc') ? 'DESC' : 'ASC';
    return " ORDER BY `$col` $dir";
}

/** Ссылка-заголовок колонки таблицы для сортировки (сохраняет поиск). */
function sort_link(string $col, string $label): string
{
    $q = $_GET;
    $q['dir'] = (($q['sort'] ?? '') === $col && ($q['dir'] ?? 'asc') === 'asc') ? 'desc' : 'asc';
    $q['sort'] = $col;
    $arrow = (($_GET['sort'] ?? '') === $col) ? ((($_GET['dir'] ?? 'asc') === 'desc') ? ' ▼' : ' ▲') : '';
    return '<a href="?' . e(http_build_query($q)) . '">' . e($label) . $arrow . '</a>';
}

/**
 * Валидация данных товара (используется в админке).
 *
 * @return array [данные, ошибки]
 */
function validate_product(array $in): array
{
    $err = [];
    $d = [
        'name' => trim($in['name'] ?? ''),
        'brand' => $in['brand'] ?? '',
        'category' => $in['category'] ?? '',
        'gender' => $in['gender'] ?? '',
        'price' => trim($in['price'] ?? ''),
        'description' => trim($in['description'] ?? ''),
        'image' => trim($in['image'] ?? ''),
    ];
    if (mb_strlen($d['name']) < 2 || mb_strlen($d['name']) > 100) $err['name'] = 'Название: от 2 до 100 символов';
    if (!in_array($d['brand'], BRANDS, true)) $err['brand'] = 'Выберите бренд из списка';
    if (!in_array($d['category'], CATEGORIES, true)) $err['category'] = 'Выберите категорию';
    if (!array_key_exists($d['gender'], GENDERS)) $err['gender'] = 'Выберите пол';
    if (!is_numeric($d['price']) || $d['price'] <= 0 || $d['price'] > 100000) $err['price'] = 'Цена: число от 0.01 до 100000';
    if (mb_strlen($d['description']) > 1000) $err['description'] = 'Описание: не более 1000 символов';
    if ($d['image'] !== '' && !filter_var($d['image'], FILTER_VALIDATE_URL)) $err['image'] = 'Ссылка на картинку некорректна';
    return [$d, $err];
}

/**
 * Валидация данных пользователя.
 *
 * @param bool $needPassword true — пароль обязателен (создание)
 * @return array [данные, ошибки]
 */
function validate_user(array $in, bool $needPassword = true): array
{
    $err = [];
    $d = [
        'username' => trim($in['username'] ?? ''),
        'email' => trim($in['email'] ?? ''),
        'password' => $in['password'] ?? '',
        'role' => $in['role'] ?? 'user',
    ];
    if (!preg_match('/^[A-Za-z0-9_]{3,20}$/', $d['username'])) $err['username'] = 'Ник: 3–20 символов (латиница, цифры, _)';
    if (!filter_var($d['email'], FILTER_VALIDATE_EMAIL) || mb_strlen($d['email']) > 100) $err['email'] = 'Некорректный e-mail';
    if (($needPassword || $d['password'] !== '') && mb_strlen($d['password']) < 6) $err['password'] = 'Пароль: минимум 6 символов';
    if (!in_array($d['role'], ['user', 'admin'], true)) $err['role'] = 'Некорректная роль';
    return [$d, $err];
}

/** Проверка занятости ника/e-mail (кроме пользователя $exceptId). */
function user_exists(string $username, string $email, int $exceptId = 0): bool
{
    $st = db()->prepare('SELECT COUNT(*) FROM users WHERE (username = ? OR email = ?) AND id <> ?');
    $st->execute([$username, $email, $exceptId]);
    return (bool)$st->fetchColumn();
}

/** Показывает ошибку под полем формы. */
function field_err(array $errors, string $key): string
{
    return isset($errors[$key]) ? '<small class="err">' . e($errors[$key]) . '</small>' : '';
}
