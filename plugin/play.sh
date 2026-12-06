#!/bin/sh
# RuneLite with the Tube Clock plugin. Start the game with this instead of the usual RuneLite.
#   ./play.sh "Character name"   picks that character of a Jagex account straight away.
cd "$(dirname "$0")" || exit 1
if [ -n "$1" ]; then ./gradlew run "-Pcharacter=$1"; else ./gradlew run; fi
status=$?
if [ $status -ne 0 ]; then
  echo
  echo "RuneLite did not start. It needs Java 11 to 21, for example Eclipse Temurin 21 (adoptium.net)."
  echo "The Java on this computer:"
  java -version
  printf "Press Enter to close. "; read -r _
fi
exit $status
