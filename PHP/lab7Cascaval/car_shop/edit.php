<?php
declare(strict_types=1);

require __DIR__ . '/src/bootstrap.php';

$id = filter_input(INPUT_GET, 'id', FILTER_VALIDATE_INT);
$car = $id === false || $id === null ? null : getCar($pdo, $id);
if ($car === null) {
    http_response_code(404);
    exit('Автомобиль не найден.');
}

$template = selectedTemplate();
$data = $_SESSION['form_data'] ?? [
    'brand_id' => (string)$car['brand_id'],
    'model' => (string)$car['model'],
    'year' => (string)$car['year'],
    'price' => (string)$car['price'],
    'description' => (string)$car['description'],
    'image_url' => (string)$car['image_url'],
];
$errors = $_SESSION['form_errors'] ?? [];
unset($_SESSION['form_data'], $_SESSION['form_errors']);

renderPage('form', [
    'title' => 'Редактировать автомобиль',
    'heading' => 'Редактирование автомобиля',
    'action' => 'update',
    'car_id' => (int)$id,
    'form_data' => $data,
    'errors' => $errors,
    'brands' => getBrands($pdo),
], $template);
