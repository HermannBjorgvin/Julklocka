@echo off
rem RuneLite with the Tube Clock plugin. Start the game with this instead of the usual RuneLite.
rem   play.bat "Character name"   picks that character of a Jagex account straight away.
cd /d "%~dp0"
if "%~1"=="" (
  call gradlew.bat run
) else (
  call gradlew.bat run "-Pcharacter=%~1"
)
if errorlevel 1 (
  echo.
  echo RuneLite did not start. It needs Java 11 to 21, for example Eclipse Temurin 21 from adoptium.net
  echo The Java on this computer:
  java -version
  pause
)
