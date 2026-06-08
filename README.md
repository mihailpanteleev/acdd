# Назначение
Программное обеспечение ACDD (Adjustible Character Device Driver) является загружаемым модулем ядра Linux. Модуль реализует символьное устройство, которое принимает данные от пользовательского приложения и преобразует их в соответствии с выбранной функцией. 
Выбор функции преобразования происходит через ioctl. Данные пользовательского приложения буферизуются в драйвере, модуль имеет отдельный буфер для каждого пользовательского приложения. Размер буфера задается через параметр при запуске модуля.  Преобразования, выполняемые драйвером:
- эхо
- преобразование в hex-строку и обратно
- преобразование в base64 и обратно
- подсчет хеша md5 или sha256
- зашифрование и расшифрование AES-128 в режиме ECB с фиксированным ключом
Модуль предназначен для ядра Linux 6.1.130.
# Сборка модуля
Для сборки модуля используется система Kbuild. Выполните в терминале для сборки:
```shell
cd ACDD
make
```
Результатом сборки будет файл ```acdd.ko```
# Загрузка и выгрузка
Для загрузки и выгрузки в Makefile предусмотрены цели start и stop.
Загрузка через make-файл:
```shell
sudo make start
```
Выгрузка через make-файл:
```shell
sudo make stop
```
Предусмотрена возможность задать размер входного буфера через параметр buf_size при загрузке модуля:
```shell
sudo insmod acdd.ko buf_size=<size>
```
Значение size может быть в диапазоне [256..65535]. Размер буфера по умолчанию - 1024 байта. 
# Использование
Для модуля создаётся файл устройства `/dev/acdd`.
Простой пример использования модуля на языке Python:
```python
#! /usr/bin/python3
import os
import fcntl


FUNC_ECHO = 0
FUNC_TO_HEX = 1
FUNC_FROM_HEX = 2
FUNC_TO_BASE64 = 3
FUNC_FROM_BASE64 = 4
FUNC_TO_MD5 = 5
FUNC_TO_SHA256 = 6
FUNC_ENCRYPT_AES = 7
FUNC_DECRYPT_AES = 8

ACDD_SET_FUNC = 1074028800 # значение ACDD_SET_FUNC из ioctl.h

ACDDevice = "/dev/acdd"

if not os.path.exists(ACDDevice):
	print(ACDDevice, "not exist")
	exit(1)

try:
	fd = os.open(ACDDevice, os.O_RDWR)
	
	fcntl.ioctl(fd, ACDD_SET_FUNC, FUNC_ECHO) # выбор функции преобразования
	
	a = b"1"*65
	os.write(fd, a)                       # запись данных в буфер устройства
	print(f"written[{len(a)}]:{a}")

	s = os.read(fd, 256)        # чтение преобразованных даннх из устройства
	print(f"read[{len(s)}]:{s}")

except FileNotFoundError as e:
	print(e.strerror)
finally:
	os.close(fd)
```
Файл ioctl.h приведён ниже, но в скрипте на Питоне я использовал непосредственное значение ACDD_SET_FUNC.
```c
#define ACDD_MAGIC 'a'
#define ACDD_SET_FUNC _IOW(ACDD_MAGIC, 0, int)
```
Константы FUNC_... из перечисления enum e_func заданы в файле e_func.h
```c
enum e_func{
	FUNC_ECHO = 0,
	FUNC_TO_HEX = 1,
	FUNC_FROM_HEX = 2,
	FUNC_TO_BASE64 = 3,
	FUNC_FROM_BASE64 = 4,
	FUNC_TO_MD5 = 5,
	FUNC_TO_SHA256 = 6,
	FUNC_ENCRYPT_AES = 7,
	FUNC_DECRYPT_AES = 8
};

```
# Драйвер в файловых системах procfs и sysfs
Драйвер представлен в procfs и sysfs по следующим путям:
- **/proc/devices** - список символьных и блочных устройств в системе
- **/proc/modules** - список модулей, загруженных в систему
- **/sys/class/** - список классов устройств
- **/sys/module/acdd** - доступ к информации о модуле, и его параметрах в частности
- **/sys/devices/virtual/** - список виртуальных устройств
- **/sys/dev/char** - список ссылок на символьные устройства
# Параметры модуля в sysfs
Модуль имеет только один параметр только для чтения `/sys/module/acdd/parameters/buf_size` который позволяет узнать размер буферов, выделяемых для приема данных от программ.