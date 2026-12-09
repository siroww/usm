<!doctype html>
<html lang="ru">
<head>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title><?= htmlspecialchars($title, ENT_QUOTES, 'UTF-8') ?> — AutoCatalog</title>
    <link rel="stylesheet" href="assets/style.css">
</head>
<body>
<header class="site-header">
    <div class="container nav">
        <a class="logo" href="index.php?template=<?= htmlspecialchars($template, ENT_QUOTES, 'UTF-8') ?>">AutoCatalog</a>
        <nav class="nav-links">
            <a href="index.php?template=<?= htmlspecialchars($template, ENT_QUOTES, 'UTF-8') ?>">Каталог</a>
            <a href="create.php?template=<?= htmlspecialchars($template, ENT_QUOTES, 'UTF-8') ?>">Добавить авто</a>
            <a href="cart.php?template=<?= htmlspecialchars($template, ENT_QUOTES, 'UTF-8') ?>">Корзина</a>
            <span class="template-switch">Шаблон:
                <a href="index.php?template=native">Native</a> · <a href="index.php?template=twig">Twig</a>
            </span>
        </nav>
    </div>
</header>
<main class="container">
    <?php if ($flash !== null): ?>
        <div class="flash <?= htmlspecialchars($flash[1], ENT_QUOTES, 'UTF-8') ?>"><?= htmlspecialchars($flash[0], ENT_QUOTES, 'UTF-8') ?></div>
    <?php endif; ?>
    <?= $content ?>
</main>
<footer><div class="container">Каталог автомобилей · PHP + PDO</div></footer>
</body>
</html>
