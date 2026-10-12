# Автоматическая установка фоновой службы

## Первый запуск после чистой установки — 12.10.2026

Если постоянный dotted-каталог отсутствует, GUI через D-Bus systemd вызывает
StartTransientUnit для своего установщика `--install-service --relaunch-gui`.
Разрешение AppLaunch предоставляет доступ к пользовательскому systemd.
Установщик создаёт каталог вне песочницы и включает фоновую службу. GUI
завершается, а установщик после закрытия его D-Bus-соединения вызывает Start
через RuntimeManager. Новая песочница уже видит постоянные настройки и БД.
При последующих запусках перезапуск GUI не нужен.

Проверено на Авроре 5.2.2.396: после установки 1.3.1 с отсутствующим каталогом
и обычного Start GUI служба стала enabled/active, журнал содержит JobRemoved done,
временная служба установщика завершилась и GUI открылся повторно. Ручной вызов
`--install-service` для этой проверки не выполнялся.

## Активация без запуска GUI

После `sdk-deploy-rpm --silent` от `defaultuser` нужно выполнить:

```sh
/usr/bin/ru.nighteugene.aurorafitness --install-service
systemctl --user is-enabled ru.nighteugene.aurorafitness-background.service
systemctl --user is-active ru.nighteugene.aurorafitness-background.service
```

`build.sh --deploy` выполняет эти шаги до запуска GUI. CLI создаёт постоянный
dotted-каталог вне песочницы, сохраняет юнит и через BandProxy вызывает
EnableUnitFiles, Reload и StartUnit/RestartUnit. Команда ждёт JobRemoved:
код 0 означает успех, 1 — ошибку, 2 — таймаут. Повторный вызов без изменения
бинаря и юнита не перезапускает работающий демон.

При чистой установке на Аврору 5.2.2.396 GUI создал отсутствовавший dotted-каталог
только внутри временного HOME песочницы. Systemd не видел сохранённый там юнит
и возвращал NoSuchUnit из EnableUnitFiles. Инициализация до первого GUI
устраняет эту причину. Сам `sdk-deploy-rpm` не вызывает CLI приложения;
RPM-скрипты APM запрещает. Для активации сразу при деплое используется CLI,
а при обычном первом запуске — описанная выше автоматическая инициализация.

На устройстве через `ssh defaultuser@192.168.2.15` проверены установка RPM,
результат JobRemoved done, enabled/active и повторная инициализация без
изменения PID демона.

## Регистрация из GUI — 09.10.2026

RPM включает юнит `ru.nighteugene.aurorafitness-background.service` в данные
приложения. При обычном запуске GUI в песочнице BandProxy сохраняет юнит в
`~/.config/ru.nighteugene.aurorafitness/` и обращается к пользовательскому
systemd по сессионной D-Bus-шине. Разрешение AppLaunch («Пользовательские службы»)
из desktop-файла предоставляет доступ к `org.freedesktop.systemd1`.

Последовательно выполняются Subscribe, EnableUnitFiles с абсолютным путём, отключение
старого ручного юнита через DisableUnitFiles, Reload и StartUnit/RestartUnit.
Ссылки автозапуска создаёт systemd вне песочницы. SHA-256 бинаря и юнита
сохраняется после сигнала JobRemoved с результатом done; изменение версии требует перезапуска.
Вызовы асинхронные с таймаутом 15 секунд, ожидание задания — до 30 секунд.
Ошибки доступны в статусе GUI и
`~/.config/ru.nighteugene.aurorafitness/service-install.log`.

Новый юнит конфликтует со старым `ru.nighteugene.aurorafitness-daemon.service`:
старый демон останавливается при запуске нового. Пересылка уведомлений остаётся
вне песочницы, GUI использует прежний D-Bus API `/band`.

Проверено на Fplus MP-67A27 без старого ручного юнита: обычный запуск через
invoker с песочницей создал службу, systemd вернул active/enabled и путь к
юниту в dotted-каталоге. D-Bus API браслета вернул ready=true, батарею 75% и
прошивку 2.3.14. Проверен переход с работающего ручного юнита: после обновления
он disabled/inactive, новый enabled/active. После закрытия и повторного открытия
GUI PID демона сохранился, журнал содержит StartUnit вместо RestartUnit.
Окончательные RPM собраны для aarch64, armv7hl, x86_64 и подписаны сертификатом
NightEugene. Подтверждение стандартных разрешений при первом запуске требуется.

## Ограничения проверки

Результат задания проверяется по JobRemoved; ранний сигнал сохраняется до
получения пути задания в ответе StartUnit. Проверены результаты done для
RestartUnit после обновления и StartUnit при повторном открытии GUI.
После удаления пакета демон ждёт 30 секунд отсутствия бинаря, отключает
свой автозапуск, удаляет скопированный юнит и завершает работу. Этот сценарий
проверен на устройстве; БД сохранилась, пакет затем установлен обратно.
Полная перезагрузка телефона в этой проверке не выполнялась.

## Почему не используются RPM-скрипты

APM отклоняет RPM-скрипты даже с выключенной валидацией. Юнит из системного
каталога внутри RPM остаётся в контейнере `/opt/app` и не виден пользовательскому
systemd. В GUI также нет исполняемого systemctl. Поэтому используется штатный
D-Bus API systemd с разрешением AppLaunch; копирование файлов в закрытые каталоги
и RPM-скрипты не нужны.

## Историческое исследование ExecDBus — 06.10.2026

Ниже сохранены результаты раннего исследования. Они не являются инструкцией
установки текущей версии; рабочая схема описана выше.

`ExecDBus` уже указан в нашем desktop-файле и обрабатывается ОС. Это
активация приложения по D-Bus, а не установка постоянно работающего
неизолированного user-демона. Заменять текущую службу этим механизмом
без изменения архитектуры нельзя.

## Проверено на Fplus MP-67A27

- Исходный desktop: `ExecDBus=/usr/bin/ru.nighteugene.aurorafitness`.
- ОС создала `/run/user/100000/dbus-1/services/ru.nighteugene.aurorafitness.service`.
  Внутри `Name=ru.nighteugene.aurorafitness`, а Exec вызывает RuntimeManager
  `InvokeIntent Start` с `preferredHandler=ru.nighteugene.aurorafitness`
  и `startDBus=true`. Отдельного одноимённого systemd user-юнита нет.
- Наш API браслета использует другое имя: `ru.nighteugene.aurorafitness.band`.
  Для него этот файл не обеспечивает активацию.
- Попытка запуска через invoker с `--daemon` отклонена sailjail:
  `Command line does not match templates`. В текущем desktop эта команда
  не объявлена. Это не доказывает, что разрешённый шаблон демона не запустится.
- В журнале invoker явно указано `enforcing sandboxing`.
- BaseTask.permission включает фильтр сессионной D-Bus-шины.
  Notifications.permission разрешает talk и broadcast для Notifications,
  но не содержит разрешения перехватывать чужие вызовы Notify.
  Поэтому перенос текущего eavesdrop-перехвата в такую службу не подтверждён
  и противоречит ранее проверенному ограничению песочницы.
- Текущая служба не останавливалась, файлы на устройстве не изменялись.

## Что потребуется для дальнейшего прототипа

Отдельно проверить объявленный шаблон ExecDBus с `--daemon`, владение
базовым D-Bus-именем, совместный запуск GUI и демона, жизненный цикл через
RuntimeManager и поддерживаемый способ получения чужих уведомлений.
Само добавление ExecDBus не обеспечивает запуск после входа пользователя.

ExecSystemService — другой механизм, введённый для профиля MDM. Наличие
его в документации не подтверждает доступность с нашим сертификатом regular.
Переход на него требует отдельной проверки актуального профиля SDK.

## Источники

- [Desktop и ExecDBus, Аврора 5.2.1](https://developer.auroraos.ru/doc/software_development/guidelines/rpm_requirements/desktop_requirements)
- [Экспорт интерфейсов D-Bus](https://developer.auroraos.ru/doc/software_development/guides/d_bus/d_bus)
- [Введение ExecSystemService для MDM](https://developer.auroraos.ru/release_notes/os_4.0.2.89)

- [systemd D-Bus API: Subscribe и JobRemoved](https://raw.githubusercontent.com/systemd/systemd/v249/man/org.freedesktop.systemd1.xml)
