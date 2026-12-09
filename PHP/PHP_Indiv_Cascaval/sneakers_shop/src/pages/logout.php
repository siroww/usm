<?php
unset($_SESSION['user']);
session_regenerate_id(true);
flash_set('Вы вышли из аккаунта');
redirect('index.php');
