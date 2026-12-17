cmake_minimum_required(VERSION 3.16)
project(GeometricGun VERSION 0.9 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
# Qt Multimedia нужен для звука. Если его нет, игра всё равно соберётся (без звука).
find_package(Qt6 QUIET OPTIONAL_COMPONENTS Multimedia)
qt_standard_project_setup()

qt_add_executable(GeometricGun
    main.cpp
    GameObject.h
    Entity.h
    Entity.cpp
    Projectile.h
    Projectile.cpp
    LaserBeam.h
    LaserBeam.cpp
    Explosion.h
    Explosion.cpp
    Particles.h
    Particles.cpp
    SoundId.h
    AudioManager.h
    AudioManager.cpp
    Weapon.h
    Weapon.cpp
    Weapons.h
    Weapons.cpp
    HealthPickup.h
    HealthPickup.cpp
    Player.h
    Player.cpp
    EnemyKind.h
    EnemyActions.h
    Enemy.h
    Enemy.cpp
    TriangleEnemy.h
    TriangleEnemy.cpp
    SquareEnemy.h
    SquareEnemy.cpp
    StarEnemy.h
    StarEnemy.cpp
    BossEnemy.h
    BossEnemy.cpp
    WaveManager.h
    WaveManager.cpp
    GameSettings.h
    GameSettings.cpp
    Menu.h
    Menu.cpp
    GameWidget.h
    GameWidget.cpp
)

target_link_libraries(GeometricGun PRIVATE Qt6::Widgets)

# звуки и музыка встраиваются прямо в программу (папка sounds)
file(GLOB SOUND_FILES RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS sounds/*.wav)
qt_add_resources(GeometricGun "sounds" PREFIX "/" FILES ${SOUND_FILES})

if(TARGET Qt6::Multimedia)
    target_link_libraries(GeometricGun PRIVATE Qt6::Multimedia)
    target_compile_definitions(GeometricGun PRIVATE HAVE_MULTIMEDIA)
    message(STATUS "Qt Multimedia найден: звук включён")
else()
    message(WARNING "Qt Multimedia не найден: игра соберётся БЕЗ звука. "
                    "Установите модуль Qt Multimedia через Qt Maintenance Tool.")
endif()

# русские надписи в исходниках (кодировка UTF-8) для компилятора MSVC
if(MSVC)
    target_compile_options(GeometricGun PRIVATE /utf-8)
endif()
