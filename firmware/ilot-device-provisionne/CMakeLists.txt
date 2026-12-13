cmake_minimum_required(VERSION 3.16)

# La version du firmware vient d'ici et se retrouve dans esp_app_desc_t.
# C'est elle que le device publie sur evt/<id>/boot et que vous verrez
# changer dans Grafana apres une mise a jour OTA.
set(PROJECT_VER "1.0.0")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(ilot-device)
