add_library(ssa_dsp STATIC)

target_sources(ssa_dsp
    PRIVATE
        core/FFTEngine.cpp
        core/FilterEngine.cpp
        core/MathUtils.cpp
        router/JsonConfigParser.cpp
        router/MultichannelRouter.cpp
        loudness/LoudnessEngine.cpp
        ssa/SSA2DEngineBase.cpp
        ssa/MiddleEngine.cpp
        ssa/TopEngine.cpp
        ssa/SphericalEnergyEngine.cpp
        view/RoomLayout.cpp
        meter/MeterConfig.cpp
        meter/MeterEngine.cpp
        meter/scales/BBCScale.cpp
        meter/scales/DBFS10msScale.cpp
        meter/scales/DINScale.cpp
        meter/scales/LUFSMomentaryScale.cpp
        meter/scales/RMSScale.cpp
        meter/scales/SamplePeakScale.cpp
        meter/scales/TruePeakScale.cpp
        meter/scales/VUScale.cpp
)

target_include_directories(ssa_dsp
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)
