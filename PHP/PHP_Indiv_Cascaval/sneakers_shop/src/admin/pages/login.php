<?php
/**
 * Окно входа в админ-панель (по имени и паролю).
 * В БД хранится хеш пароля (bcrypt); введённый пароль сверяется с ним через password_verify().
 * Допускаются только пользователи с ролью admin.
 */
$error = '';
$username = '';

if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    csrf_check();
    $username = trim($_POST['username'] ?? '');
    $st = db()->prepare('SELECT * FROM users WHERE username = ? AND role = "admin"');
    $st->execute([$username]);
    $u = $st->fetch();
    if ($u && password_verify($_POST['password'] ?? '', $u['password_hash'])) {
        session_regenerate_id(true);
        $_SESSION['admin'] = ['id' => (int)$u['id'], 'username' => $u['username']];
        redirect('admin.php');
    }
    $error = 'Неверное имя или пароль';
}
?>
<div class="form-box">
    <h1>Вход в админ-панель</h1>
    <?php if ($error): ?><div class="flash err"><?= e($error) ?></div><?php endif; ?>
    <form method="post">
        <?= csrf_field() ?>
        <label>Имя <input type="text" name="username" required value="<?= e($username) ?>"></label>
        <label>Пароль <input type="password" name="password" required></label>
        <button class="btn">Войти</button>
    </form>
</div>
