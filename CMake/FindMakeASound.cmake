include(CPM)

CPMAddPackage(
        NAME MakeASound
        GITHUB_REPOSITORY eyalamirmusic/MakeASound
        # develop, 2026-12-30
        GIT_TAG 04b9b7d4fcb91f7204e05e28fbd032564222b4e2
        EXCLUDE_FROM_ALL YES
        OPTIONS
            "MAKEASOUND_BUILD_SPEECH OFF"
            "MAKEASOUND_BUILD_PLUGIN OFF"
            "MAKEASOUND_BUILD_HOSTING OFF")
