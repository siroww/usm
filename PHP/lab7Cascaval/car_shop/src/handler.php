<?php
declare(strict_types=1);

require_once __DIR__ . '/bootstrap.php';

/**
 * Обрабатывает POST-действия каталога и перенаправляет обратно на страницу.
 */
function handlePost(PDO $pdo): never
{
    if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
        header('Location: ../index.php');
        exit;
    }

    verifyCsrfToken();
    $action = (string)($_POST['action'] ?? '');
    $template = in_array($_POST['template'] ?? '', ['native', 'twig'], true)
        ? (string)$_POST['template']
        : 'native';
    $carId = filter_var($_POST['car_id'] ?? null, FILTER_VALIDATE_INT);
    $redirect = '../index.php?template=' . $template;

    if ($action === 'update' && ($carId === false || $carId < 1 || getCar($pdo, $carId) === null)) {
        http_response_code(404);
        exit('Автомобиль не найден.');
    }

    if ($action === 'create' || $action === 'update') {
        $brands = getBrands($pdo);
        [$data, $errors] = validateCar($_POST, $brands);
        if ($errors !== []) {
            $_SESSION['form_errors'] = $errors;
            $_SESSION['form_data'] = $data;
            $redirect = $action === 'create'
                ? '../create.php?template=' . $template
                : '../edit.php?id=' . (int)$carId . '&template=' . $template;
            $_SESSION['flash'] = ['Проверьте поля формы.', 'error'];
        } elseif ($action === 'create') {
            createCar($pdo, [
                'brand_id' => (int)$data['brand_id'],
                'model' => $data['model'],
                'year' => (int)$data['year'],
                'price' => $data['price'],
                'description' => $data['description'],
                'image_url' => $data['image_url'],
            ]);
            $_SESSION['flash'] = ['Автомобиль добавлен.', 'success'];
        } else {
            updateCar($pdo, $carId, [
                'brand_id' => (int)$data['brand_id'],
                'model' => $data['model'],
                'year' => (int)$data['year'],
                'price' => $data['price'],
                'description' => $data['description'],
                'image_url' => $data['image_url'],
            ]);
            $_SESSION['flash'] = ['Изменения сохранены.', 'success'];
        }
    } elseif ($action === 'delete') {
        if ($carId === false || $carId < 1 || !deleteCar($pdo, $carId)) {
            $_SESSION['flash'] = ['Автомобиль не найден.', 'error'];
        } else {
            unset($_SESSION['likes'][$carId], $_SESSION['cart'][$carId]);
            $_SESSION['flash'] = ['Автомобиль удалён.', 'success'];
        }
    } elseif ($action === 'like' || $action === 'cart_add' || $action === 'cart_remove') {
        if ($carId === false || $carId < 1 || getCar($pdo, $carId) === null) {
            $_SESSION['flash'] = ['Автомобиль не найден.', 'error'];
        } elseif ($action === 'like') {
            if (isset($_SESSION['likes'][$carId])) {
                unset($_SESSION['likes'][$carId]);
            } else {
                $_SESSION['likes'][$carId] = true;
            }
        } elseif ($action === 'cart_add') {
            $_SESSION['cart'][$carId] = min(99, (int)($_SESSION['cart'][$carId] ?? 0) + 1);
            $_SESSION['flash'] = ['Автомобиль добавлен в корзину.', 'success'];
        } else {
            unset($_SESSION['cart'][$carId]);
            $_SESSION['flash'] = ['Автомобиль удалён из корзины.', 'success'];
        }
    } else {
        http_response_code(400);
        exit('Неизвестное действие.');
    }

    header('Location: ' . $redirect);
    exit;
}

handlePost($pdo);
