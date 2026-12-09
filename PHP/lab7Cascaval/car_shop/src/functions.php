<?php
declare(strict_types=1);

/**
 * Возвращает список брендов для форм и фильтров.
 *
 * @return list<array{id:int,name:string}>
 */
function getBrands(PDO $pdo): array
{
    return $pdo->query('SELECT id, name FROM brands ORDER BY name')->fetchAll();
}

/**
 * Ищет автомобили по тексту и возвращает вместе с названием бренда.
 *
 * @return list<array<string,mixed>>
 */
function searchCars(PDO $pdo, string $query = ''): array
{
    $sql = 'SELECT cars.*, brands.name AS brand_name
            FROM cars JOIN brands ON brands.id = cars.brand_id';
    $params = [];

    if ($query !== '') {
        $sql .= ' WHERE cars.model LIKE :model
                  OR brands.name LIKE :brand
                  OR cars.description LIKE :description
                  OR CAST(cars.year AS CHAR) LIKE :year';
        $pattern = '%' . $query . '%';
        $params = [
            'model' => $pattern,
            'brand' => $pattern,
            'description' => $pattern,
            'year' => $pattern,
        ];
    }

    $sql .= ' ORDER BY cars.created_at DESC, cars.id DESC';
    $statement = $pdo->prepare($sql);
    $statement->execute($params);

    return $statement->fetchAll();
}

/**
 * Возвращает одну машину с названием бренда или null, если запись отсутствует.
 *
 * @return array<string,mixed>|null
 */
function getCar(PDO $pdo, int $id): ?array
{
    $statement = $pdo->prepare(
        'SELECT cars.*, brands.name AS brand_name
         FROM cars JOIN brands ON brands.id = cars.brand_id
         WHERE cars.id = :id'
    );
    $statement->execute(['id' => $id]);
    $car = $statement->fetch();

    return $car === false ? null : $car;
}

/**
 * Возвращает выбранные машины в порядке, заданном базой данных.
 *
 * @param list<int> $ids
 * @return list<array<string,mixed>>
 */
function getCarsByIds(PDO $pdo, array $ids): array
{
    if ($ids === []) {
        return [];
    }

    $placeholders = implode(', ', array_fill(0, count($ids), '?'));
    $statement = $pdo->prepare(
        "SELECT cars.*, brands.name AS brand_name
         FROM cars JOIN brands ON brands.id = cars.brand_id
         WHERE cars.id IN ($placeholders)
         ORDER BY cars.created_at DESC, cars.id DESC"
    );
    $statement->execute($ids);

    return $statement->fetchAll();
}

/**
 * Создаёт запись автомобиля.
 *
 * @param array{brand_id:int,model:string,year:int,price:string,description:string,image_url:string} $car
 */
function createCar(PDO $pdo, array $car): int
{
    $statement = $pdo->prepare(
        'INSERT INTO cars (brand_id, model, year, price, description, image_url)
         VALUES (:brand_id, :model, :year, :price, :description, :image_url)'
    );
    $statement->execute($car);

    return (int)$pdo->lastInsertId();
}

/**
 * Обновляет запись автомобиля.
 *
 * @param array{brand_id:int,model:string,year:int,price:string,description:string,image_url:string} $car
 */
function updateCar(PDO $pdo, int $id, array $car): void
{
    $car['id'] = $id;
    $statement = $pdo->prepare(
        'UPDATE cars
         SET brand_id = :brand_id, model = :model, year = :year,
             price = :price, description = :description, image_url = :image_url
         WHERE id = :id'
    );
    $statement->execute($car);
}

/**
 * Удаляет автомобиль и сообщает, была ли удалена запись.
 */
function deleteCar(PDO $pdo, int $id): bool
{
    $statement = $pdo->prepare('DELETE FROM cars WHERE id = :id');
    $statement->execute(['id' => $id]);

    return $statement->rowCount() > 0;
}

/**
 * Проверяет данные формы автомобиля и возвращает нормализованные значения с ошибками.
 *
 * @param array<string,mixed> $input
 * @param list<array{id:int,name:string}> $brands
 * @return array{0:array<string,string>,1:array<string,string>}
 */
function validateCar(array $input, array $brands): array
{
    $readString = static fn(string $key): string =>
        is_scalar($input[$key] ?? null) ? trim((string)$input[$key]) : '';
    $data = [
        'brand_id' => $readString('brand_id'),
        'model' => $readString('model'),
        'year' => $readString('year'),
        'price' => $readString('price'),
        'description' => $readString('description'),
        'image_url' => $readString('image_url'),
    ];
    $errors = [];
    $brandIds = array_map(static fn(array $brand): int => (int)$brand['id'], $brands);

    if (filter_var($data['brand_id'], FILTER_VALIDATE_INT) === false
        || !in_array((int)$data['brand_id'], $brandIds, true)) {
        $errors['brand_id'] = 'Выберите бренд из списка.';
    }
    if ($data['model'] === '' || strlen($data['model']) > 120) {
        $errors['model'] = 'Укажите модель (не более 120 символов).';
    }
    $year = filter_var($data['year'], FILTER_VALIDATE_INT);
    if ($year === false || $year < 1886 || $year > (int)date('Y') + 1) {
        $errors['year'] = 'Укажите корректный год выпуска.';
    }
    if (!is_numeric($data['price']) || (float)$data['price'] <= 0 || (float)$data['price'] > 9999999999) {
        $errors['price'] = 'Цена должна быть больше нуля и не превышать 9 999 999 999.';
    }
    if (strlen($data['description']) > 5000) {
        $errors['description'] = 'Описание не должно превышать 5000 символов.';
    }
    if (strlen($data['image_url']) > 2048
        || ($data['image_url'] !== ''
            && (!filter_var($data['image_url'], FILTER_VALIDATE_URL)
                || !in_array(strtolower((string)parse_url($data['image_url'], PHP_URL_SCHEME)), ['http', 'https'], true)))) {
        $errors['image_url'] = 'Укажите корректную ссылку изображения (http или https).';
    }

    return [$data, $errors];
}

/**
 * Возвращает CSRF-токен текущей сессии.
 */
function csrfToken(): string
{
    if (!isset($_SESSION['csrf_token'])) {
        $_SESSION['csrf_token'] = bin2hex(random_bytes(32));
    }

    return $_SESSION['csrf_token'];
}

/**
 * Проверяет CSRF-токен, переданный POST-формой.
 */
function verifyCsrfToken(): void
{
    $submitted = $_POST['csrf_token'] ?? '';
    if (!is_string($submitted) || !hash_equals(csrfToken(), $submitted)) {
        http_response_code(403);
        exit('Недействительный CSRF-токен. Обновите страницу и повторите попытку.');
    }
}

/**
 * Отображает представление выбранным шаблонизатором.
 *
 * @param array<string,mixed> $data
 */
function renderPage(string $name, array $data, string $engine): void
{
    $data['template'] = $engine;
    $data['csrf_token'] = csrfToken();
    $data['flash'] = $_SESSION['flash'] ?? null;
    unset($_SESSION['flash']);

    if ($engine === 'twig') {
        if (!class_exists(\Twig\Environment::class)) {
            throw new RuntimeException('Twig не установлен. Выполните composer install в корне проекта.');
        }

        $loader = new \Twig\Loader\FilesystemLoader(dirname(__DIR__) . '/templates/twig');
        $twig = new \Twig\Environment($loader, ['autoescape' => 'html']);
        echo $twig->render($name . '.twig', $data);
        return;
    }

    $templatePath = dirname(__DIR__) . '/templates/native/' . $name . '.php';
    if (!is_file($templatePath)) {
        throw new RuntimeException('Не найден нативный шаблон: ' . $name);
    }

    extract($data, EXTR_SKIP);
    ob_start();
    require $templatePath;
    $content = (string)ob_get_clean();
    require dirname(__DIR__) . '/templates/native/layout.php';
}

/**
 * Возвращает поддерживаемый движок шаблонов из query string.
 */
function selectedTemplate(): string
{
    $template = $_GET['template'] ?? 'native';

    return in_array($template, ['native', 'twig'], true) ? $template : 'native';
}
