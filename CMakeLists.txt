cmake_minimum_required(VERSION 3.10.0)
project(FHGR_Informatik_Class_Project VERSION 0.1.0 LANGUAGES C)

add_executable(FHGR_Informatik_Class_Project 
main.c
src/oiia_cat.c
src/oiia_cat_sound.c
src/norg_gui.c
src/norg_eQuiz.c
src/R_FARBDECODIERER.c
src/sofort_quiz.c
src/zahlenumwandler.c
src/team_elektronik.c
src/sqlite3.c
src/formelsammlung.c
src/cap1.c
src/Common.c
src/math_time_game.c
src/Unit_Converter.c
src/studienplaner.c
src/studienplaner/faecher.c
src/studienplaner/lernzeit.c
src/studienplaner/noten.c
src/studienplaner/termine.c
)

add_custom_command(TARGET FHGR_Informatik_Class_Project POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/src/equations.sqlite"
        "$<TARGET_FILE_DIR:FHGR_Informatik_Class_Project>/equations.sqlite"
    COMMENT "Kopiere equations.sqlite in das Zielverzeichnis..."
)
