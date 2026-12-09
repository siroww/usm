<?php
declare(strict_types=1);

require __DIR__ . '/src/bootstrap.php';

$query = trim((string)($_GET['q'] ?? ''));
$template = selectedTemplate();
$cars = searchCars($pdo, $query);

renderPage('list', [
    'title' => 'Каталог автомобилей',
    'cars' => $cars,
    'query' => $query,
    'likes' => $_SESSION['likes'],
    'cart' => $_SESSION['cart'],
], $template);
