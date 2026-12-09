-- phpMyAdmin SQL Dump
-- version 5.2.1
-- https://www.phpmyadmin.net/
--
-- Хост: localhost
-- Время создания: Дек 08 2026 г., 14:06
-- Версия сервера: 10.4.28-MariaDB
-- Версия PHP: 8.2.4

SET SQL_MODE = "NO_AUTO_VALUE_ON_ZERO";
START TRANSACTION;
SET time_zone = "+00:00";


/*!40101 SET @OLD_CHARACTER_SET_CLIENT=@@CHARACTER_SET_CLIENT */;
/*!40101 SET @OLD_CHARACTER_SET_RESULTS=@@CHARACTER_SET_RESULTS */;
/*!40101 SET @OLD_COLLATION_CONNECTION=@@COLLATION_CONNECTION */;
/*!40101 SET NAMES utf8mb4 */;

--
-- База данных: `sneakers_shop`
--

-- --------------------------------------------------------

--
-- Структура таблицы `cart`
--

CREATE TABLE `cart` (
  `id` int(11) NOT NULL,
  `user_id` int(11) NOT NULL,
  `product_id` int(11) NOT NULL,
  `size` tinyint(4) NOT NULL,
  `qty` int(11) NOT NULL DEFAULT 1
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- --------------------------------------------------------

--
-- Структура таблицы `likes`
--

CREATE TABLE `likes` (
  `user_id` int(11) NOT NULL,
  `product_id` int(11) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

--
-- Дамп данных таблицы `likes`
--

INSERT INTO `likes` (`user_id`, `product_id`) VALUES
(2, 12),
(4, 10);

-- --------------------------------------------------------

--
-- Структура таблицы `products`
--

CREATE TABLE `products` (
  `id` int(11) NOT NULL,
  `name` varchar(100) NOT NULL,
  `brand` varchar(50) NOT NULL,
  `category` varchar(50) NOT NULL,
  `gender` enum('men','women','unisex') NOT NULL DEFAULT 'unisex',
  `price` decimal(10,2) NOT NULL,
  `description` text DEFAULT NULL,
  `image` varchar(255) DEFAULT NULL,
  `created_at` timestamp NOT NULL DEFAULT current_timestamp()
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

--
-- Дамп данных таблицы `products`
--

INSERT INTO `products` (`id`, `name`, `brand`, `category`, `gender`, `price`, `description`, `image`, `created_at`) VALUES
(1, 'Air Max 90', 'Nike', 'Лайфстайл', 'unisex', 140.00, 'Классика с видимой воздушной подушкой Air.', '', '2026-11-23 06:59:54'),
(2, 'Pegasus 40', 'Nike', 'Бег', 'men', 130.00, 'Универсальные беговые кроссовки на каждый день.', '', '2026-11-23 06:59:54'),
(3, 'Dunk Low', 'Nike', 'Лайфстайл', 'unisex', 115.00, 'Культовая модель, вышедшая из баскетбола.', '', '2026-11-23 06:59:54'),
(4, 'Ultraboost Light', 'Adidas', 'Бег', 'men', 190.00, 'Мягкая амортизация Boost для длинных дистанций.', '', '2026-11-23 06:59:54'),
(5, 'Samba OG', 'Adidas', 'Лайфстайл', 'unisex', 100.00, 'Футбольное наследие в повседневном стиле.', '', '2026-11-23 06:59:54'),
(6, 'Forum Low', 'Adidas', 'Баскетбол', 'women', 110.00, 'Низкие кроссовки в стиле 80-х.', '', '2026-11-23 06:59:54'),
(7, 'Suede Classic', 'Puma', 'Лайфстайл', 'unisex', 80.00, 'Замшевые кроссовки, ставшие иконой уличной моды.', '', '2026-11-23 06:59:54'),
(8, 'Velocity Nitro 2', 'Puma', 'Бег', 'women', 120.00, 'Лёгкие и отзывчивые беговые кроссовки.', '', '2026-11-23 06:59:54'),
(9, '574 Core', 'New Balance', 'Лайфстайл', 'unisex', 95.00, 'Удобная повседневная модель на каждый день.', '', '2026-11-23 06:59:54'),
(10, 'Fresh Foam 1080', 'New Balance', 'Бег', 'women', 165.00, 'Максимальный комфорт для длинных забегов.', '', '2026-11-23 06:59:54'),
(12, 'Chuck 70 High', 'Converse', 'Лайфстайл', 'unisex', 90.00, 'Высокие кеды с плотным холстом.', 'https://sportlandia.md/image/cache/avif/catalog/products/81/VN0A5FCBY281/1-700x700.avif', '2026-11-23 06:59:54');

-- --------------------------------------------------------

--
-- Структура таблицы `users`
--

CREATE TABLE `users` (
  `id` int(11) NOT NULL,
  `username` varchar(20) NOT NULL,
  `email` varchar(100) NOT NULL,
  `password_hash` varchar(255) NOT NULL,
  `role` enum('user','admin') NOT NULL DEFAULT 'user',
  `created_at` timestamp NOT NULL DEFAULT current_timestamp()
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

--
-- Дамп данных таблицы `users`
--

INSERT INTO `users` (`id`, `username`, `email`, `password_hash`, `role`, `created_at`) VALUES
(1, 'admin', 'admin@shop.com', '$2y$10$K6SLlU.c1TWp1ILJt188zu6.TGBjL/LOLht98BQbOXDiBh2wr29nC', 'admin', '2026-11-23 07:58:44'),
(2, 'asd', 'asd@gmail.com', '$2y$12$3j89ul4RATUyawNykK10cu77GfQ2pcoCUBz7r0F1mBDVyRJ8EIgaG', 'user', '2026-11-23 08:02:10'),
(3, 'admin2', 'ad@gmail.com', '$2y$12$Vzm5E3qzm1X6FlFS4YKikeYZ0IuamXpbudYugTGu5CDQQIcYLlopu', 'admin', '2026-11-23 08:02:40'),
(4, 'kaskaval', 'asd123@gmail.com', '$2y$12$Jb3/0blPH.uvqDeLaT6IC.3DDzbpFTJC9Hzh8rNubtmwBxN/HD/vy', 'user', '2026-11-24 11:27:41'),
(5, 'kaskaval1', 'kaskavalstepan1@gmail.com', '$2y$12$L9xw35TEzBomG8VZTFqBku3fqkHA5VYGSI2juPYF62GypjRlyINyO', 'user', '2026-11-24 13:08:46');

--
-- Индексы сохранённых таблиц
--

--
-- Индексы таблицы `cart`
--
ALTER TABLE `cart`
  ADD PRIMARY KEY (`id`),
  ADD UNIQUE KEY `user_id` (`user_id`,`product_id`,`size`),
  ADD KEY `product_id` (`product_id`);

--
-- Индексы таблицы `likes`
--
ALTER TABLE `likes`
  ADD PRIMARY KEY (`user_id`,`product_id`),
  ADD KEY `product_id` (`product_id`);

--
-- Индексы таблицы `products`
--
ALTER TABLE `products`
  ADD PRIMARY KEY (`id`);

--
-- Индексы таблицы `users`
--
ALTER TABLE `users`
  ADD PRIMARY KEY (`id`),
  ADD UNIQUE KEY `username` (`username`),
  ADD UNIQUE KEY `email` (`email`);

--
-- AUTO_INCREMENT для сохранённых таблиц
--

--
-- AUTO_INCREMENT для таблицы `cart`
--
ALTER TABLE `cart`
  MODIFY `id` int(11) NOT NULL AUTO_INCREMENT, AUTO_INCREMENT=4;

--
-- AUTO_INCREMENT для таблицы `products`
--
ALTER TABLE `products`
  MODIFY `id` int(11) NOT NULL AUTO_INCREMENT, AUTO_INCREMENT=14;

--
-- AUTO_INCREMENT для таблицы `users`
--
ALTER TABLE `users`
  MODIFY `id` int(11) NOT NULL AUTO_INCREMENT, AUTO_INCREMENT=6;

--
-- Ограничения внешнего ключа сохраненных таблиц
--

--
-- Ограничения внешнего ключа таблицы `cart`
--
ALTER TABLE `cart`
  ADD CONSTRAINT `cart_ibfk_1` FOREIGN KEY (`user_id`) REFERENCES `users` (`id`) ON DELETE CASCADE,
  ADD CONSTRAINT `cart_ibfk_2` FOREIGN KEY (`product_id`) REFERENCES `products` (`id`) ON DELETE CASCADE;

--
-- Ограничения внешнего ключа таблицы `likes`
--
ALTER TABLE `likes`
  ADD CONSTRAINT `likes_ibfk_1` FOREIGN KEY (`user_id`) REFERENCES `users` (`id`) ON DELETE CASCADE,
  ADD CONSTRAINT `likes_ibfk_2` FOREIGN KEY (`product_id`) REFERENCES `products` (`id`) ON DELETE CASCADE;
COMMIT;

/*!40101 SET CHARACTER_SET_CLIENT=@OLD_CHARACTER_SET_CLIENT */;
/*!40101 SET CHARACTER_SET_RESULTS=@OLD_CHARACTER_SET_RESULTS */;
/*!40101 SET COLLATION_CONNECTION=@OLD_COLLATION_CONNECTION */;
