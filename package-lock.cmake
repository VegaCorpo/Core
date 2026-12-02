# Common
CPMDeclarePackage(Common
        GIT_TAG v0.4.5
        GITHUB_REPOSITORY VegaCorpo/Common
        SYSTEM YES
        EXCLUDE_FROM_ALL YES
)

# boost
CPMDeclarePackage(Boost
        URL https://github.com/boostorg/boost/releases/download/boost-1.89.0/boost-1.89.0-cmake.tar.gz
        OPTIONS "BOOST_INCLUDE_LIBRARIES dll"
        SYSTEM YES
        EXCLUDE_FROM_ALL YES
)
