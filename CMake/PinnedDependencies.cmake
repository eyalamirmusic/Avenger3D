include(CPM)

# eacp and MakeASound fetch these from their main branches. Declared here first,
# they come at one commit each whoever asks for them: neither a moving branch nor
# an old copy of one in CPM's source cache can change a build.
#
# All are main as of 2026-12-30.
CPMDeclarePackage(ESIMD
        NAME ESIMD
        GITHUB_REPOSITORY eyalamirmusic/ESIMD
        GIT_TAG 457e473a54bbd7beee6a1c6eed44606d633bf5e8)

CPMDeclarePackage(ResEmbed
        NAME ResEmbed
        GITHUB_REPOSITORY eyalamirmusic/ResEmbed
        GIT_TAG 64c297eb76c4bf44386814050ed429d49a37e674)

CPMDeclarePackage(Miro
        NAME Miro
        GITHUB_REPOSITORY eyalamirmusic/Miro
        GIT_TAG b986964aa1bfd798c1aa804936e46596199d6734)

CPMDeclarePackage(EADataStructures
        NAME EADataStructures
        GITHUB_REPOSITORY eyalamirmusic/cpp_data_structures
        GIT_TAG 312c21acca1485c32fc8c8f41540134e29cb0508)

CPMDeclarePackage(ScopedMemoryAllocations
        NAME ScopedMemoryAllocations
        GITHUB_REPOSITORY eyalamirmusic/ScopedMemoryAllocations
        GIT_TAG 2dafae276fd6d1b5e2cdca5fd57cade1f64a03ae)
