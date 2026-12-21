use crate::charset::Charset;
use crate::compiler_args::{CompilerFlavor, LanguageStandard};
use crate::compiler_options::{CompilerOptions, InlineSemantics};
use crate::diagnostics::{DiagnosticContext, Warning};
use crate::standard_features::{Availability, StandardFeatures};
use crate::target_info::TargetInfo;

use std::sync::Arc;

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Dialect {
    flavor: CompilerFlavor,
    standard: LanguageStandard,
    features: StandardFeatures,
    target: Arc<TargetInfo>,
    options: CompilerOptions,
}

impl Dialect {
    pub fn new(
        flavor: CompilerFlavor,
        standard: LanguageStandard,
        target: TargetInfo,
        options: CompilerOptions,
    ) -> Self {
        let mut target = options.effective_target(target);
        if flavor.is_msvc() {
            target.execution_charset = options
                .microsoft
                .execution_charset
                .unwrap_or(Charset::WINDOWS_1252);
        }
        if flavor.is_gcc() {
            if let Some((charset, _)) = options.gnu_charsets.execution {
                target.execution_charset = charset;
            }
            if let Some((charset, _)) = options.gnu_charsets.wide_execution {
                target.wide_execution_swapped = charset.endian != target.endian;
            }
        }
        let mut features = StandardFeatures::for_compiler(
            standard,
            flavor,
            &target,
            options.microsoft,
            options.graphs,
        );
        features.c11_keywords = !flavor.is_msvc() || options.explicit_standard;
        if flavor.is_gcc() && options.diagnostics.permissive {
            features.valueless_return_in_nonvoid = true;
            features.value_return_in_void = true;
        }
        if flavor.is_gcc() && !standard.at_least_c99() {
            features.value_return_in_void = true;
        }
        if !flavor.is_msvc() {
            let diagnostics = DiagnosticContext {
                options: &options.diagnostics,
                standard,
                flavor,
            };
            if diagnostics.severity(Warning::ImplicitInt) == Some(miette::Severity::Error) {
                features.implicit_int = Availability::Rejected;
            } else if !features.implicit_int.is_accepted()
                && !(flavor.is_clang() && standard.at_least_c23())
            {
                features.implicit_int = Availability::Extension;
            }
        }
        if let Some(enabled) = options.gnu_keywords {
            let gnu = if enabled {
                Availability::Extension
            } else {
                Availability::Rejected
            };
            features.keyword_asm = gnu;
            for keyword in [&mut features.keyword_typeof, &mut features.keyword_inline] {
                if *keyword != Availability::Standard {
                    *keyword = gnu;
                }
            }
        }
        features.gnu_inline_asm = options.gnu_inline_asm;
        features.empty_parens_are_prototype |= !options.knr_functions;
        Self {
            flavor,
            standard,
            features,
            target: Arc::new(target),
            options,
        }
    }

    pub fn for_flavor(flavor: CompilerFlavor, target: TargetInfo) -> Self {
        Self::new(
            flavor,
            LanguageStandard::default_for(flavor),
            target,
            CompilerOptions::for_flavor(flavor),
        )
    }

    pub fn source_charset(&self) -> Charset {
        match self.flavor.is_msvc() {
            true => self
                .options
                .microsoft
                .source_charset
                .unwrap_or(Charset::WINDOWS_1252),
            false => self.options.gnu_charsets.input.unwrap_or(Charset::Utf8),
        }
    }

    pub fn flavor(&self) -> CompilerFlavor {
        self.flavor
    }

    pub fn standard(&self) -> LanguageStandard {
        self.standard
    }

    pub fn features(&self) -> StandardFeatures {
        self.features
    }

    pub fn target(&self) -> &TargetInfo {
        &self.target
    }

    pub fn target_arc(&self) -> Arc<TargetInfo> {
        Arc::clone(&self.target)
    }

    pub fn options(&self) -> &CompilerOptions {
        &self.options
    }

    pub fn inline_semantics(&self) -> InlineSemantics {
        self.options
            .inline_semantics
            .unwrap_or(self.features.inline_semantics)
    }
}
