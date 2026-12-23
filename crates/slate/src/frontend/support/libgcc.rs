mod __slate_libgcc {
    #[link(name = "gcc", kind = "static", modifiers = "-bundle")]
    unsafe extern "C" {}
}
