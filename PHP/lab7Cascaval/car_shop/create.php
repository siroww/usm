<?php
declare(strict_types=1);

require __DIR__ . '/src/bootstrap.php';

$template = selectedTemplate();
$data = $_SESSION['form_data'] ?? [
    'brand_id' => '',
    'model' => '',
    'year' => '',
    'price' => '',
    'description' => '',
    'image_url' => '',
];
$errors = $_SESSION['form_errors'] ?? [];
unset($_SESSION['form_data'], $_SESSION['form_errors']);

renderPage('form', [
    'title' => 'Добавить автомобиль',
    'heading' => 'Новый автомобиль',
    'action' => 'create',
    'car_id' => null,
    'form_data' => $data,
    'errors' => $errors,
    'brands' => getBrands($pdo),
], $template);
