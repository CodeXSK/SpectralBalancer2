cmake_minimum_required(VERSION 3.19)
project(SpectralBalancerFast11SEM)
build_gmpi_plugin(PROJECT_NAME ${PROJECT_NAME} HAS_DSP SOURCE_FILES SpectralBalancerFast11SEM.cpp)
