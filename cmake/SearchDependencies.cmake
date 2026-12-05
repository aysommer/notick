function(add_search_dependencies)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
    set(CMAKE_AUTOMOC OFF)
    set(CMAKE_AUTOUIC OFF)
    set(SPM_ENABLE_SHARED OFF)
    set(SPM_ENABLE_TCMALLOC OFF)
    set(SPM_BUILD_TEST OFF)
    FetchContent_Declare(sentencepiece
        URL https://codeload.github.com/google/sentencepiece/tar.gz/refs/tags/v0.2.1
        URL_HASH SHA256=c1a59e9259c9653ad0ade653dadff074cd31f0a6ff2a11316f67bee4189a8f1b
    )
    FetchContent_MakeAvailable(sentencepiece)
    set_property(DIRECTORY "${sentencepiece_SOURCE_DIR}" PROPERTY EXCLUDE_FROM_ALL TRUE)
    foreach(tool spm_encode spm_decode spm_normalize spm_train spm_export_vocab sentencepiece_train-static)
        if(TARGET ${tool})
            set_target_properties(${tool} PROPERTIES EXCLUDE_FROM_ALL TRUE)
        endif()
    endforeach()
    FetchContent_Declare(notick_ort
        URL https://api.nuget.org/v3-flatcontainer/microsoft.ml.onnxruntime/1.23.2/microsoft.ml.onnxruntime.1.23.2.nupkg
        URL_HASH SHA256=25fe172f7fcdf34f2b5b02c8b997f6b88abc282956849d4af4335af23d0c4e4a
        DOWNLOAD_NAME onnxruntime.zip
    )
    FetchContent_MakeAvailable(notick_ort)
    target_include_directories(notick SYSTEM PRIVATE
        "${notick_ort_SOURCE_DIR}/build/native/include"
        "${sentencepiece_SOURCE_DIR}/src"
    )
    target_link_libraries(notick PRIVATE sentencepiece-static Qt6::Sql)

    set(NOTICK_MODEL_DIR "" CACHE PATH "Directory with the pinned notick search assets")
    if(NOTICK_MODEL_DIR)
        set(model_dir "${NOTICK_MODEL_DIR}")
        verify_search_asset("${model_dir}/model.onnx"
            dd476dd0c2514e9b9be83aeb3853fac0763e0bdf4a71645407587d77c48a2d88)
        verify_search_asset("${model_dir}/sentencepiece.bpe.model"
            cfc8146abe2a0488e9e2a0c56de7952f7c11ab059eca145a0a727afce0db2865)
    else()
        set(model_dir "${CMAKE_BINARY_DIR}/search-assets")
        set(base "https://huggingface.co/intfloat/multilingual-e5-small/resolve/614241f622f53c4eeff9890bdc4f31cfecc418b3/onnx")
        fetch_verified_file("${base}/model_qint8_avx512_vnni.onnx" "${model_dir}/model.onnx"
            dd476dd0c2514e9b9be83aeb3853fac0763e0bdf4a71645407587d77c48a2d88)
        fetch_verified_file("${base}/sentencepiece.bpe.model" "${model_dir}/sentencepiece.bpe.model"
            cfc8146abe2a0488e9e2a0c56de7952f7c11ab059eca145a0a727afce0db2865)
    endif()

    if(WIN32)
        set(runtime_dir "${notick_ort_SOURCE_DIR}/runtimes/win-x64/native")
        set(runtime_files "${runtime_dir}/onnxruntime.dll" "${runtime_dir}/onnxruntime_providers_shared.dll")
    else()
        set(runtime_dir "${notick_ort_SOURCE_DIR}/runtimes/linux-x64/native")
        set(runtime_files "${runtime_dir}/libonnxruntime.so" "${runtime_dir}/libonnxruntime_providers_shared.so")
    endif()
    add_custom_target(notick_search_assets ALL
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:notick>/search-model"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${runtime_files} "${model_dir}/model.onnx" "${model_dir}/sentencepiece.bpe.model"
            "$<TARGET_FILE_DIR:notick>/search-model"
        VERBATIM
    )
    add_dependencies(notick_search_assets notick)

    install(FILES ${runtime_files} "${model_dir}/model.onnx" "${model_dir}/sentencepiece.bpe.model"
        DESTINATION "${CMAKE_INSTALL_BINDIR}/search-model"
    )

    if(NOTICK_BUILD_INSTALLER)
        set(model_card "${CMAKE_BINARY_DIR}/search-assets/E5-model-card.md")
        file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/search-assets")
        fetch_verified_file(
            "https://huggingface.co/intfloat/multilingual-e5-small/raw/614241f622f53c4eeff9890bdc4f31cfecc418b3/README.md"
            "${model_card}" 0038de97aee16258cecbad7ffda4b4febd6953e747a00e0ddbc8e6ed241e9c1c)
        install(FILES "${model_card}" DESTINATION licenses)
        install(FILES "${notick_ort_SOURCE_DIR}/LICENSE" DESTINATION licenses RENAME ONNX-Runtime-LICENSE.txt)
        install(FILES "${notick_ort_SOURCE_DIR}/ThirdPartyNotices.txt" DESTINATION licenses RENAME ONNX-Runtime-Notices.txt)
        install(FILES "${sentencepiece_SOURCE_DIR}/LICENSE" DESTINATION licenses RENAME SentencePiece-LICENSE.txt)
    endif()
endfunction()

function(verify_search_asset path expected)
    if(NOT EXISTS "${path}")
        message(FATAL_ERROR "Missing search model asset: ${path}")
    endif()
    file(SHA256 "${path}" actual)
    if(NOT actual STREQUAL expected)
        message(FATAL_ERROR "Unexpected SHA-256 for search model asset: ${path}")
    endif()
endfunction()

function(fetch_verified_file url path expected)
    if(EXISTS "${path}")
        file(SHA256 "${path}" actual)
        if(actual STREQUAL expected)
            return()
        endif()
    endif()
    file(DOWNLOAD "${url}" "${path}.part" EXPECTED_HASH "SHA256=${expected}" TLS_VERIFY ON)
    file(RENAME "${path}.part" "${path}")
endfunction()
