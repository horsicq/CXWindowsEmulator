# Keep the unscripted control and all published snapshots fresh on repeated runs.
string(RANDOM LENGTH 12 run_id)
set(dir "${dir}/run-${run_id}")
file(MAKE_DIRECTORY "${dir}")
imports(kernel32 ExitProcess@4 CreateDirectoryA@8 CreateFileA@28 WriteFile@20 CloseHandle@4)

function(check_extraction mode required expected_error)
    set(root "${dir}/${mode}")
    configure_file("${dir}/guest.exe" "${root}/guest/guest.exe" COPYONLY)
    if(mode STREQUAL "populated")
        file(WRITE "${root}/guest/payload/sentinel.txt" "existing data")
    endif()
    file(WRITE "${root}/extract.ds" "
function getScriptInfo() { return {name: 'Text fixture', version: '1.0'}; }
function init() {
    DEBUGGER.extractionManifest('report.json', 'output', 'C:/payload', ['${required}'], getScriptInfo());
    DEBUGGER.create(function() {
        if ('${mode}' === 'checkpoint' || '${mode}' === 'stop') {
            DEBUGGER.hookApi('kernel32.dll!ExitProcess', 1, function(call) {
                if (call.args[0] !== 0) throw 'Guest failed to write the payload';
                if ('${mode}' === 'checkpoint') DEBUGGER.extractionCheckpoint();
                DEBUGGER.stop();
            });
        }
    });
}
")
    execute_process(COMMAND "${emulator}" --workdir guest --script extract.ds guest/guest.exe
        WORKING_DIRECTORY "${root}" TIMEOUT 30 RESULT_VARIABLE status OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(mode STREQUAL "populated")
        file(READ "${root}/guest/payload/sentinel.txt" sentinel)
        if(NOT sentinel STREQUAL "existing data" OR EXISTS "${root}/guest/payload/hello.txt")
            message(FATAL_ERROR "${arch} changed the populated guest destination")
        endif()
    elseif(EXISTS "${root}/guest/payload")
        message(FATAL_ERROR "${arch} ${mode} modified the guest input")
    endif()
    if(err MATCHES "xxemul API stub|unsupported instruction")
        message(FATAL_ERROR "${arch} ${mode} used a stub\n${err}")
    endif()
    if(expected_error)
        if(NOT status MATCHES "^[1-9][0-9]*$" OR NOT err MATCHES "${expected_error}"
           OR EXISTS "${root}/report.json" OR EXISTS "${root}/output")
            message(FATAL_ERROR "${arch} ${mode} expected '${expected_error}' (${status})\n${out}\n${err}")
        endif()
        return()
    endif()
    if(NOT status STREQUAL "0")
        message(FATAL_ERROR "${arch} ${mode} failed (${status})\n${out}\n${err}")
    endif()
    file(READ "${root}/report.json" report)
    string(JSON producer GET "${report}" producer api)
    string(JSON script GET "${report}" script name)
    string(JSON code_type TYPE "${report}" guestExitCode)
    if(mode STREQUAL "checkpoint")
        string(JSON completion GET "${report}" completion)
        if(NOT code_type STREQUAL "NULL" OR NOT completion STREQUAL "checkpoint")
            message(FATAL_ERROR "Unexpected checkpoint result\n${report}")
        endif()
    else()
        string(JSON code GET "${report}" guestExitCode)
        if(NOT code_type STREQUAL "NUMBER" OR NOT code STREQUAL "0")
            message(FATAL_ERROR "Unexpected guest exit\n${report}")
        endif()
    endif()
    if(NOT producer STREQUAL "DEBUGGER.extractionManifest" OR NOT script STREQUAL "Text fixture")
        message(FATAL_ERROR "Unexpected extraction producer\n${report}")
    endif()
    file(READ "${root}/output/C/payload/hello.txt" text)
    if(NOT text STREQUAL "Hello from the guest!")
        message(FATAL_ERROR "Unexpected extracted text: ${text}")
    endif()
    string(SHA256 digest "${text}")
    string(LENGTH "${text}" size)
    foreach(list IN ITEMS files requiredPayloads)
        string(JSON count LENGTH "${report}" ${list})
        string(JSON path GET "${report}" ${list} 0 path)
        string(JSON bytes GET "${report}" ${list} 0 size)
        string(JSON hash GET "${report}" ${list} 0 sha256)
        if(NOT count EQUAL 1 OR NOT path STREQUAL "hello.txt" OR NOT bytes EQUAL size OR NOT hash STREQUAL digest)
            message(FATAL_ERROR "Invalid ${list} entry\n${report}")
        endif()
    endforeach()
endfunction()

function(check_guest)
    check_extraction(normal hello.txt "")
    check_extraction(checkpoint hello.txt "")
    check_extraction(missing missing.txt "Required payload 'missing.txt' is missing")
    check_extraction(populated hello.txt "Cannot prepare safe extraction reporting")
    check_extraction(stop hello.txt "Extraction checkpoint and guest stop do not match")
    file(REMOVE_RECURSE "${dir}")
endfunction()
