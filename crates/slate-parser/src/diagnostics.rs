use crate::compiler_args::{CompilerFlavor, LanguageStandard};
use miette::Severity;
use std::collections::BTreeMap;

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord)]
pub enum Warning {
    LongLong,
    C99Compat,
    C11C23Compat,
    ImplicitlyUnsignedLiteral,
    IntegerLiteralTooLarge,
    BitIntExtension,
    C23Extensions,
    PointerSign,
    IncompatiblePointerTypesDiscardsQualifiers,
    IncompatiblePointerTypes,
    PointerTypeMismatch,
    IntConversion,
    PointerIntegerCompare,
    CompareDistinctPointerTypes,
    ConflictingTypes,
    ParameterAlignment,
    IgnoredAttributes,
    UnknownAttributes,
    DeprecatedNonPrototype,
    ImplicitFunctionDeclaration,
    BuiltinDeclarationMismatch,
    ImplicitInt,
    MacroRedefined,
    BuiltinMacroRedefined,
    Deprecated,
    Traditional,
    JumpSehFinally,
    ExtraTokens,
    ExtraSemi,
    ExtraTopLevelSemi,
    CastLvalue,
    BlockScopeFunction,
    UnrepresentableCharacter,
    EscapeOutOfRange,
    PrefixedCharacterConstant,
    HigherPrecisionForComplexDivision,
    UnderlyingCvQualifierIgnored,
    SpeculationBarrier,
    ShiftCountOverflow,
    ShiftCountNegative,
    Openmp,
    Cpp,
}

impl From<crate::ir::ctype::ConversionWarning> for Warning {
    fn from(warning: crate::ir::ctype::ConversionWarning) -> Self {
        use crate::ir::ctype::ConversionWarning as Source;
        match warning {
            Source::IntConversion => Self::IntConversion,
            Source::IncompatiblePointerTypes => Self::IncompatiblePointerTypes,
            Source::IncompatiblePointerTypesDiscardsQualifiers => {
                Self::IncompatiblePointerTypesDiscardsQualifiers
            }
            Source::PointerSign => Self::PointerSign,
        }
    }
}

impl Warning {
    pub const ALL: &[Self] = &[
        Self::LongLong,
        Self::C99Compat,
        Self::C11C23Compat,
        Self::ImplicitlyUnsignedLiteral,
        Self::IntegerLiteralTooLarge,
        Self::BitIntExtension,
        Self::C23Extensions,
        Self::PointerSign,
        Self::IncompatiblePointerTypesDiscardsQualifiers,
        Self::IncompatiblePointerTypes,
        Self::PointerTypeMismatch,
        Self::IntConversion,
        Self::PointerIntegerCompare,
        Self::CompareDistinctPointerTypes,
        Self::ConflictingTypes,
        Self::ParameterAlignment,
        Self::IgnoredAttributes,
        Self::UnknownAttributes,
        Self::DeprecatedNonPrototype,
        Self::ImplicitFunctionDeclaration,
        Self::BuiltinDeclarationMismatch,
        Self::ImplicitInt,
        Self::MacroRedefined,
        Self::BuiltinMacroRedefined,
        Self::Deprecated,
        Self::Traditional,
        Self::JumpSehFinally,
        Self::ExtraTokens,
        Self::ExtraSemi,
        Self::ExtraTopLevelSemi,
        Self::CastLvalue,
        Self::BlockScopeFunction,
        Self::UnrepresentableCharacter,
        Self::HigherPrecisionForComplexDivision,
        Self::UnderlyingCvQualifierIgnored,
        Self::SpeculationBarrier,
        Self::ShiftCountOverflow,
        Self::ShiftCountNegative,
        Self::Openmp,
        Self::Cpp,
    ];

    pub fn name(self) -> &'static str {
        match self {
            Self::Openmp => "openmp",
            Self::Cpp => "cpp",
            Self::LongLong => "long-long",
            Self::C99Compat => "c99-compat",
            Self::C11C23Compat => "c11-c23-compat",
            Self::ImplicitlyUnsignedLiteral => "implicitly-unsigned-literal",
            Self::IntegerLiteralTooLarge => "integer-literal-too-large",
            Self::BitIntExtension => "bit-int-extension",
            Self::C23Extensions => "c23-extensions",
            Self::PointerSign => "pointer-sign",
            Self::IncompatiblePointerTypesDiscardsQualifiers => {
                "incompatible-pointer-types-discards-qualifiers"
            }
            Self::IncompatiblePointerTypes => "incompatible-pointer-types",
            Self::PointerTypeMismatch => "pointer-type-mismatch",
            Self::IntConversion => "int-conversion",
            Self::PointerIntegerCompare => "pointer-integer-compare",
            Self::CompareDistinctPointerTypes => "compare-distinct-pointer-types",
            Self::ConflictingTypes => "conflicting-types",
            Self::ParameterAlignment => "parameter-alignment",
            Self::IgnoredAttributes => "ignored-attributes",
            Self::UnknownAttributes => "unknown-attributes",
            Self::DeprecatedNonPrototype => "deprecated-non-prototype",
            Self::ImplicitFunctionDeclaration => "implicit-function-declaration",
            Self::BuiltinDeclarationMismatch => "builtin-declaration-mismatch",
            Self::ImplicitInt => "implicit-int",
            Self::MacroRedefined => "macro-redefined",
            Self::BuiltinMacroRedefined => "builtin-macro-redefined",
            Self::Deprecated => "deprecated",
            Self::Traditional => "traditional",
            Self::JumpSehFinally => "jump-seh-finally",
            Self::ExtraTokens => "extra-tokens",
            Self::ExtraSemi => "extra-semi",
            Self::ExtraTopLevelSemi => "extra-top-level-semi",
            Self::CastLvalue => "cast-lvalue",
            Self::BlockScopeFunction => "block-scope-function",
            Self::UnrepresentableCharacter => "unrepresentable-character",
            Self::EscapeOutOfRange => "escape-out-of-range",
            Self::PrefixedCharacterConstant => "prefixed-character-constant",
            Self::HigherPrecisionForComplexDivision => "higher-precision-for-complex-division",
            Self::UnderlyingCvQualifierIgnored => "underlying-cv-qualifier-ignored",
            Self::SpeculationBarrier => "speculation-barrier",
            Self::ShiftCountOverflow => "shift-count-overflow",
            Self::ShiftCountNegative => "shift-count-negative",
        }
    }

    pub fn from_name(name: &str) -> Option<Self> {
        Self::ALL
            .iter()
            .copied()
            .find(|warning| warning.name() == name)
    }

    pub fn group(name: &str) -> Vec<Self> {
        match name {
            "implicit" => vec![Self::ImplicitFunctionDeclaration, Self::ImplicitInt],
            "#warnings" => vec![Self::Cpp],
            _ => Self::from_name(name).into_iter().collect(),
        }
    }

    fn is_pedantic(self) -> bool {
        matches!(
            self,
            Self::LongLong
                | Self::BitIntExtension
                | Self::C11C23Compat
                | Self::C23Extensions
                | Self::PointerSign
                | Self::IncompatiblePointerTypesDiscardsQualifiers
                | Self::MacroRedefined
                | Self::BuiltinMacroRedefined
                | Self::Deprecated
                | Self::ExtraSemi
                | Self::EscapeOutOfRange
        )
    }

    fn msvc_level(self) -> Option<u32> {
        match self {
            Self::CastLvalue | Self::ExtraTopLevelSemi | Self::BlockScopeFunction => Some(4),
            _ => None,
        }
    }

    fn default_severity(
        self,
        standard: LanguageStandard,
        flavor: CompilerFlavor,
    ) -> DefaultSeverity {
        match self {
            Self::LongLong
            | Self::BitIntExtension
            | Self::C11C23Compat
            | Self::Traditional
            | Self::ExtraSemi => DefaultSeverity::Ignored,
            Self::DeprecatedNonPrototype if !flavor.is_clang() => DefaultSeverity::Ignored,
            Self::BuiltinDeclarationMismatch if !flavor.is_gcc() => DefaultSeverity::Ignored,
            Self::ImplicitFunctionDeclaration | Self::ImplicitInt => {
                if flavor.is_msvc() || !standard.at_least_c99() {
                    DefaultSeverity::Ignored
                } else {
                    DefaultSeverity::Error
                }
            }
            Self::C99Compat if standard.at_least_c99() => DefaultSeverity::Ignored,
            Self::IncompatiblePointerTypes | Self::IntConversion => match flavor {
                CompilerFlavor::Msvc => DefaultSeverity::Warning,
                CompilerFlavor::Gcc if !standard.at_least_c99() => DefaultSeverity::Warning,
                _ => DefaultSeverity::Error,
            },
            _ => DefaultSeverity::Warning,
        }
    }
}

/// what a warning is before any -W flag applies. `Error` is clang's DefaultError
/// and gcc's permerror: still silenced by -Wno-X and demoted by -Wno-error=X.
#[derive(Clone, Copy, PartialEq, Eq)]
enum DefaultSeverity {
    Ignored,
    Warning,
    Error,
}

impl DefaultSeverity {
    fn is_enabled(self) -> bool {
        self != Self::Ignored
    }

    fn is_error(self) -> bool {
        self == Self::Error
    }
}

impl std::fmt::Display for Warning {
    fn fmt(&self, formatter: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        formatter.write_str(self.name())
    }
}

#[derive(Debug, Clone, Copy, Default, PartialEq, Eq)]
struct WarningSetting {
    enabled: Option<bool>,
    error: Option<bool>,
    no_error_from_group: bool,
}

#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct DiagnosticOptions {
    pub werror: bool,
    pub pedantic: bool,
    pub pedantic_errors: bool,
    pub ignore_warnings: bool,
    pub permissive: bool,
    pub msvc_warning_level: Option<u32>,
    settings: BTreeMap<Warning, WarningSetting>,
}

impl DiagnosticOptions {
    pub fn set_enabled(&mut self, warning: Warning, enabled: bool) {
        self.settings.entry(warning).or_default().enabled = Some(enabled);
    }

    pub fn set_error(&mut self, warning: Warning, error: bool) {
        let setting = self.settings.entry(warning).or_default();
        setting.error = Some(error);
        setting.no_error_from_group = false;
    }

    // gcc's -Wno-error=<group> leaves the group's members alone; clang's reaches them
    pub fn set_no_error_from_group(&mut self, warning: Warning) {
        let setting = self.settings.entry(warning).or_default();
        setting.error = Some(false);
        setting.no_error_from_group = true;
    }
}

/// the diagnostic options together with what they are interpreted against: a
/// warning's default severity depends on the standard and the compiler flavor.
#[derive(Clone, Copy)]
pub struct DiagnosticContext<'a> {
    pub options: &'a DiagnosticOptions,
    pub standard: LanguageStandard,
    pub flavor: CompilerFlavor,
}

impl DiagnosticContext<'_> {
    pub fn severity(&self, warning: Warning) -> Option<Severity> {
        self.severity_as(warning, warning.is_pedantic())
    }

    pub fn severity_as(&self, warning: Warning, pedantic: bool) -> Option<Severity> {
        let default = match warning.msvc_level() {
            Some(level)
                if !self.flavor.is_msvc()
                    || self.options.msvc_warning_level.unwrap_or(1) < level =>
            {
                DefaultSeverity::Ignored
            }
            _ => warning.default_severity(self.standard, self.flavor),
        };
        self.resolve(warning, default, pedantic)
    }

    pub fn severity_error_by_default(&self, warning: Warning) -> Option<Severity> {
        self.resolve(warning, DefaultSeverity::Error, warning.is_pedantic())
    }

    fn resolve(
        &self,
        warning: Warning,
        default: DefaultSeverity,
        pedantic: bool,
    ) -> Option<Severity> {
        let options = self.options;
        let mut setting = options.settings.get(&warning).copied().unwrap_or_default();
        if setting.no_error_from_group && self.flavor.is_gcc() {
            setting.error = None;
        }
        let pedantic_group = pedantic && (options.pedantic || options.pedantic_errors);
        if !setting
            .enabled
            .unwrap_or(default.is_enabled() || pedantic_group || setting.error == Some(true))
        {
            return None;
        }
        if options.ignore_warnings {
            return (default.is_error() && setting.error != Some(false)).then_some(Severity::Error);
        }
        let error = setting.error.unwrap_or(
            options.werror
                || (default.is_error() && !options.permissive)
                || (options.pedantic_errors && pedantic),
        );
        Some(if error {
            Severity::Error
        } else {
            Severity::Warning
        })
    }
}
