include(CPM)

CPMAddPackage(
        NAME EACPModels
        GITHUB_REPOSITORY eyalamirmusic/EACPModels
        # main, 2026-12-30
        GIT_TAG fd10b1c4ea1c207bd7f740989d972925f552b0de
        EXCLUDE_FROM_ALL YES
        OPTIONS
            "EACP_MODELS_ENABLE_EXAMPLES OFF"
            "EACP_MODELS_ENABLE_TESTS OFF")
