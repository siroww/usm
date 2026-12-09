<?php
$error = '';
if ($_SERVER['REQUEST_METHOD'] === 'POST') {
    csrf_check();
    $email = trim($_POST['email'] ?? '');
    $st = db()->prepare('SELECT * FROM users WHERE email = ?');
    $st->execute([$email]);
    $u = $st->fetch();
    if ($u && password_verify($_POST['password'] ?? '', $u['password_hash'])) {
        session_regenerate_id(true);
        $_SESSION['user'] = ['id' => (int)$u['id'], 'username' => $u['username']];
        flash_set('Добро пожаловать, ' . $u['username'] . '!');
        redirect('index.php');
    }
    $error = 'Неверный e-mail или пароль';
}
?>
<div class="form-box">
    <h1>Вход</h1>
    <?php if ($error): ?><div class="flash err"><?= e($error) ?></div><?php endif; ?>
    <form method="post">
        <?= csrf_field() ?>
        <label>E-mail <input type="email" name="email" required value="<?= e($_POST['email'] ?? '') ?>"></label>
        <label>Пароль <input type="password" name="password" required></label>
        <button class="btn">Войти</button>
    </form>
    <p>Нет аккаунта? <a href="index.php?page=register">Регистрация</a></p>
</div>
