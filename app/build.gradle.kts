plugins {
    alias(libs.plugins.android.application)
}

android {
    namespace = "com.dzullzulianty.aotfreedom"
    compileSdk = 36

    defaultConfig {
        applicationId = "com.dzullzulianty.aotfreedom"
        minSdk = 26
        targetSdk = 35
        versionCode = 5
        versionName = "0.5.0-stage3c"

        ndk {
            abiFilters += "arm64-v8a"
        }

        externalNativeBuild {
            cmake {
                cppFlags += listOf("-std=c++20", "-Wall", "-Wextra")
            }
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }

    buildFeatures {
        buildConfig = true
    }

    packaging {
        jniLibs {
            useLegacyPackaging = false
        }
    }
}
