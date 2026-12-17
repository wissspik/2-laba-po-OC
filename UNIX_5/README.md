# Лабораторная работа № 5. Имитатор /dev/zero

Модуль создаёт блочное устройство `/dev/zero_blk` размером 16 МиБ.
Обработчик синхронно заполняет нулями все сегменты запроса чтения
через `zero_fill_bio()`. Остальные операции завершаются ошибкой.
Память под содержимое диска не выделяется. В конце диска чтение возвращает EOF.

## Сборка и загрузка

Для Ubuntu понадобятся инструменты сборки и заголовки запущенного ядра.
Выполнить из каталога UNIX_5 в учебной виртуальной машине.

```bash
sudo apt install build-essential linux-headers-$(uname -r)
make
sudo insmod zero_blk.ko
sudo udevadm settle
```

## Проверка

```bash
lsblk -b -o NAME,SIZE,RO /dev/zero_blk
sudo cmp -n 16777216 /dev/zero_blk /dev/zero && echo "Все байты равны нулю"
sudo dd if=/dev/zero of=/dev/zero_blk bs=512 count=1 conv=notrunc
```

Ожидаются размер 16777216 байт, флаг RO равный 1 и успешное сравнение.
Последняя команда проверяет запрет записи и должна завершиться ошибкой.

## Выгрузка и очистка

```bash
sudo rmmod zero_blk
make clean
```
