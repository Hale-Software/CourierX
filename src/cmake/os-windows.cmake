configure_file(cmake/windows/courierx.rc.in courierx.rc)

target_sources(
        courierx
        PRIVATE
        cmake/windows/courierx.manifest
        courierx.rc
)
