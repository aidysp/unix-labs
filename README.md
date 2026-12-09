# Лабораторная работа №5. Имитатор `/dev/zero` (блочное устройство)

## Описание задачи
Разработка загружаемого модуля ядра Linux (LKM), реализующего виртуальное блочное устройство `/dev/myzero`, аналогичное по функции чтения устройству `/dev/zero`.

### Основные особенности реализации:
* **Только чтение (`READ`)**: при получении запросов на чтение драйвер заполняет переданные сегменты памяти нулями (`0x00`) через `kmap_local_page()` и `memset()`, не выделяя физическую память под хранение содержимого диска (объявленный размер — 10 МБ).
* **Запрет записи (`WRITE`)**: на уровне диска установлен режим Read-Only (`set_disk_ro(my_disk, 1)`), а в обработчике очереди запросов `myzero_queue_rq()` любые операции, отличные от `READ`, отклоняются с кодом `BLK_STS_IOERR`.
* **Архитектура `blk-mq`**: взаимодействие с блочным слоем ядра (Linux 7.0) организовано в синхронном режиме через многопоточную очередь запросов (`blk_mq_tag_set` и `gendisk`).

---

## Структура репозитория
* `myzero.c` — исходный код модуля ядра.
* `Makefile` — сценарий сборки модуля средствами системы сборки ядра (Kbuild).
* `README.md` — описание и результаты тестирования.

---

## Сборка, загрузка и тестирование

### 1. Сборка модуля
```bash
make
```

**Вывод:**
```text
make -C /lib/modules/7.0.0-44-generic/build M=/home/aidys/tsu/unix/lab modules
make[1]: Entering directory '/usr/src/linux-headers-7.0.0-44-generic'
  CC [M]  myzero.o
  MODPOST Module.symvers
  CC [M]  myzero.mod.o
  CC [M]  .module-common.o
  LD [M]  myzero.ko
make[1]: Leaving directory '/usr/src/linux-headers-7.0.0-44-generic'
```

---

### 2. Загрузка модуля и проверка устройства
```bash
sudo insmod myzero.ko
lsblk /dev/myzero
```

**Вывод:**
```text
NAME   MAJ:MIN RM SIZE RO TYPE MOUNTPOINTS
myzero 251:0    0  10M  1 disk 
```
*(Колонка `RO = 1` подтверждает, что устройство зарегистрировано в режиме «только для чтения»).*

---

### 3. Проверка операции записи (отклоняется ошибкой)
```bash
sudo dd if=/dev/urandom of=/dev/myzero bs=4k count=1
```

**Вывод:**
```text
dd: IO error: Permission denied
```

---

### 4. Проверка операции чтения (возвращает нули)
```bash
sudo dd if=/dev/myzero bs=1M count=5 | hexdump -C
```

**Вывод:**
```text
00000000  00 00 00 00 00 00 00 00  00 00 00 00 00 00 00 00  |................|
*
5+0 records in
5+0 records out
5242880 bytes (5.2 MB, 5.0 MiB) copied, 0.0112099 s, 477 MB/s
00500000
```

---

### 5. Выгрузка модуля и очистка временных файлов
```bash
sudo rmmod myzero
make clean
```

