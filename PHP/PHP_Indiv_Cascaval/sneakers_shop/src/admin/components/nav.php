<header class="navbar admin-nav">
    <div class="container nav-inner">
        <span class="logo">⚙ Админ-панель</span>
        <nav>
            <a href="admin.php?page=products">Товары</a>
            <a href="admin.php?page=users">Пользователи</a>
        </nav>
        <div class="profile">
            <span class="nick">👤 <?= e($admin['username']) ?></span>
            <a href="admin.php?page=logout">Выйти</a>
        </div>
    </div>
</header>
