include(CPM)

# Both libraries sit on eacp, under this one CPM name. It comes first so that
# the deployment target and the options below reach everything built after it.
# A local tree is used with -DCPM_eacp_SOURCE=<path>.
CPMAddPackage(
        NAME eacp
        GITHUB_REPOSITORY eyalamirmusic/eacp
        # develop, 2026-12-30
        GIT_TAG 5a7c1193d66b48704ddbeee87cbbbe3a885074c1
        EXCLUDE_FROM_ALL YES
        OPTIONS
            "EACP_BUILD_WEBVIEW OFF")
