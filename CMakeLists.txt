# Build of the NaI(Tl) low-threshold simulation (executable: sim).
#
#   cmake .. [-DUSE_MT=ON] [-DUSE_CRY=OFF]
#   make -j
#
# Options:
#   USE_MT  (OFF) multithreaded run manager; needs a multithreaded Geant4.
#   USE_CRY (ON)  CRY cosmic-ray generator; set CRY_PATH below.
cmake_minimum_required(VERSION 3.16 FATAL_ERROR)

project(Simulation)

find_package(Geant4 REQUIRED ui_all vis_all)
#find_package(Geant4 REQUIRED)

option(USE_MT "Use the multithreaded Geant4 run manager" OFF)

if(USE_MT AND NOT Geant4_multithreaded_FOUND)
	message(FATAL_ERROR "USE_MT=ON requires a multithreaded Geant4 installation.")
endif()


if(USE_MT)
	add_definitions(-DUSE_MT)
endif(USE_MT)

# CRY: headers from ${CRY_PATH}/src, library ${CRY_PATH}/lib/libCRY.a and
# data from ${CRY_PATH}/data. The path is machine-specific.
option(USE_CRY "Switch CRY ON/OFF" ON)
if(USE_CRY)
	set(CRY_PATH "/home/kirtikesh/Softwares/cry_v1.7")
	include_directories(${CRY_PATH}/src)
	add_definitions(-DUSE_CRY)
endif(USE_CRY)

include(${Geant4_USE_FILE})
include_directories(${PROJECT_SOURCE_DIR}/inc)
include_directories(../..)

# All sources in src/ and headers in inc/.
file(GLOB sources ${PROJECT_SOURCE_DIR}/src/*.cc) # ${PROJECT_SOURCE_DIR}/src/*.cpp)
file(GLOB headers ${PROJECT_SOURCE_DIR}/inc/*.hh) # ${PROJECT_SOURCE_DIR}/inc/*.h)

# Copy macros, shell scripts and dat/*.txt (e.g. cry_input.txt) to the
# build directory, where sim is run. Copied at configure time: re-run cmake
# after editing them.
file(GLOB MACRO_FILES
	"mac/*.mac"
)

file(GLOB BASH_FILES
	"mac/*.sh"
)

file(COPY ${MACRO_FILES} DESTINATION ${PROJECT_BINARY_DIR})
file(COPY ${BASH_FILES} DESTINATION ${PROJECT_BINARY_DIR})

file(GLOB DATA_FILES
	"dat/*.txt"
)

file(COPY ${DATA_FILES} DESTINATION ${PROJECT_BINARY_DIR})

add_executable(sim sim.cc ${sources} ${headers})
if(USE_CRY)
	target_compile_definitions(sim PRIVATE CRY_PATH="${CRY_PATH}" CRY_DATA_PATH="${CRY_PATH}/data")
	target_link_libraries(sim ${Geant4_LIBRARIES} ${CRY_PATH}/lib/libCRY.a)
else()
	target_link_libraries(sim ${Geant4_LIBRARIES})
endif(USE_CRY)

add_custom_target(Simulation DEPENDS sim)
