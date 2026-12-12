extern crate cbindgen;

fn main() {
    use std::env;

    // Regenerate when the lockfile (and therefore the tracks_rs revision) changes.
    println!("cargo:rerun-if-changed=Cargo.lock");
    println!("cargo:rerun-if-changed=build.rs");

    let crate_dir = env::var("CARGO_MANIFEST_DIR").unwrap();

    // cbindgen runs `cargo rustc -Zunpretty=expanded` on bs-mapping-data so it can read the
    // macro-generated `NoodleEasing` enum. That needs nightly features.
    //
    // SAFETY: build scripts are single threaded at this point.
    unsafe {
        env::set_var("RUSTC_BOOTSTRAP", "1");
    }

    // Mirrors tracks-rs' own cbindgen.toml.
    let mut config = cbindgen::Config::default();
    config.parse.parse_deps = true;
    config.parse.include = Some(vec!["bs-mapping-data".to_owned()]);
    config.parse.expand.crates = vec!["bs-mapping-data".to_owned()];
    config.export.include = vec!["NoodleEasing".to_owned()];
    // Keep the historical C++ name used by Easings.h and the other mods.
    config
        .export
        .rename
        .insert("NoodleEasing".to_owned(), "Functions".to_owned());

    cbindgen::Builder::new()
        .with_crate_and_name(&crate_dir, "tracks_rs")
        .with_config(config)
        .with_only_target_dependencies(true)
        .with_language(cbindgen::Language::C)
        .with_namespaces(&["Tracks", "ffi"])
        .with_cpp_compat(true)
        .with_pragma_once(true)
        .generate()
        .expect("Unable to generate bindings")
        .write_to_file("../shared/bindings.h");
}
