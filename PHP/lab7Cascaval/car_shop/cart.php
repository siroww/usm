<?php
declare(strict_types=1);

require __DIR__ . '/src/bootstrap.php';

$template = selectedTemplate();
$quantities = $_SESSION['cart'];
$cars = getCarsByIds($pdo, array_map('intval', array_keys($quantities)));
$total = 0.0;
foreach ($cars as &$car) {
    $car['quantity'] = (int)($quantities[$car['id']] ?? 0);
    $total += (float)$car['price'] * $car['quantity'];
}
unset($car);

renderPage('cart', [
    'title' => 'Корзина',
    'cars' => $cars,
    'total' => $total,
], $template);
