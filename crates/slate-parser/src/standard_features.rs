use crate::compiler_args::{CompilerFlavor, LanguageStandard};
use crate::compiler_options::{InlineSemantics, MicrosoftFlags, SourceGraphs};

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Availability {
    Standard,
    Extension,
    Rejected,
}

impl Availability {
    pub fn is_accepted(self) -> bool {
        !matches!(self, Self::Rejected)
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MicrosoftIntegerLiterals {
    Rejected,
    Wrapping,
    Checked { int128: bool },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum IntegerLiteralRules {
    Standard,
    Gcc,
    Msvc,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct StandardFeatures {
    pub c11_keywords: bool,
    pub keyword_alignas: Availability,
    pub keyword_alignof: Availability,
    pub keyword_bool_true_false: Availability,
    pub keyword_nullptr: Availability,
    pub keyword_static_assert: Availability,
    pub keyword_thread_local: Availability,
    pub keyword_restrict: Availability,
    pub keyword_asm: Availability,
    pub keyword_inline: Availability,
    pub keyword_typeof: Availability,
    pub keyword_typeof_unqual: Availability,
    pub keyword_constexpr: Availability,
    pub keyword_float16: Availability,
    pub long_long_type: Availability,
    pub decimal_floating_point: Availability,
    pub bit_int_type: Availability,
    pub implicit_int: Availability,
    pub identifier_list_definitions: Availability,
    pub unnamed_definition_parameters: Availability,
    pub unicode_literal_prefixes: Availability,
    pub u8_character_constant: Availability,
    pub u8_literals_are_unsigned: bool,
    pub digit_separators: bool,
    pub raw_string_literals: bool,
    pub identifier_ucns: bool,
    pub identifier_utf8: bool,
    pub octal_prefix: bool,
    pub keyword_countof: bool,
    pub keyword_type_limits: bool,
    pub named_loops: bool,
    pub selection_declarations: bool,
    pub static_assert_expressions: bool,
    pub compound_literal_storage: Availability,
    pub enumerators_have_enum_type: bool,
    pub conditional_pointers: crate::sema::PointerMerge,
    pub compatible_tag_redefinitions: bool,
    pub control_statement_scopes: bool,
    pub auto_type_inference: bool,
    pub empty_parens_are_prototype: bool,
    pub main_implicit_return_zero: bool,
    pub valueless_return_in_nonvoid: bool,
    pub value_return_in_void: bool,
    pub inline_semantics: InlineSemantics,
    pub ms_extensions: bool,
    pub microsoft_extensions: bool,
    pub microsoft_compatibility: bool,
    pub microsoft_anonymous_records: bool,
    pub microsoft_integer_literals: MicrosoftIntegerLiterals,
    pub gnu_floating_keywords: bool,
    pub integer_literal_rules: IntegerLiteralRules,
    pub keyword_float80: bool,
    pub fixed_point_keywords: bool,
    pub x86_segment_keywords: bool,
    pub nullability_keywords: bool,
    pub trigraphs: bool,
    pub whitespace_line_splice: bool,
    pub digraphs: bool,
    pub dollars_in_identifiers: bool,
    pub blocks: bool,
    pub defer_ts: bool,
    pub pascal_strings: bool,
    pub scope_token: bool,
    pub elifdef_directives: bool,
    pub gnu_inline_asm: bool,
    pub gnu_asm_keywords: bool,
}

impl StandardFeatures {
    pub fn is_alignas_spelling(&self, name: &str) -> bool {
        (name == "alignas" && self.keyword_alignas.is_accepted())
            || (name == "_Alignas" && self.c11_keywords)
    }

    fn new(standard: LanguageStandard) -> Self {
        use Availability::{Extension, Rejected, Standard};
        let c89 = matches!(
            standard,
            LanguageStandard::C89 | LanguageStandard::C94 | LanguageStandard::Gnu89
        );
        let c11 = standard.at_least_c11();
        let c23 = standard.at_least_c23();
        let c23_keyword = if c23 { Standard } else { Rejected };
        Self {
            c11_keywords: true,
            keyword_alignas: c23_keyword,
            keyword_alignof: c23_keyword,
            keyword_bool_true_false: c23_keyword,
            keyword_nullptr: c23_keyword,
            keyword_static_assert: c23_keyword,
            keyword_thread_local: c23_keyword,
            keyword_restrict: if c89 { Rejected } else { Standard },
            keyword_asm: if standard.is_gnu() {
                Extension
            } else {
                Rejected
            },
            keyword_inline: match (c89, standard.is_gnu()) {
                (false, _) => Standard,
                (true, true) => Extension,
                (true, false) => Rejected,
            },
            keyword_typeof: match (c23, standard.is_gnu()) {
                (true, _) => Standard,
                (false, true) => Extension,
                (false, false) => Rejected,
            },
            keyword_typeof_unqual: c23_keyword,
            keyword_constexpr: c23_keyword,
            keyword_float16: if c23 { Standard } else { Extension },
            long_long_type: if c89 { Extension } else { Standard },
            decimal_floating_point: if c23 { Standard } else { Extension },
            bit_int_type: if c23 { Standard } else { Extension },
            implicit_int: if c89 { Standard } else { Rejected },
            identifier_list_definitions: if c23 { Rejected } else { Standard },
            unnamed_definition_parameters: if c23 { Standard } else { Extension },
            unicode_literal_prefixes: if c11 { Standard } else { Rejected },
            u8_character_constant: c23_keyword,
            u8_literals_are_unsigned: c23,
            digit_separators: c23,
            raw_string_literals: standard.is_gnu() && !c89,
            identifier_ucns: !c89,
            identifier_utf8: true,
            octal_prefix: true,
            keyword_countof: true,
            keyword_type_limits: matches!(
                standard,
                LanguageStandard::C2y | LanguageStandard::Gnu2y
            ),
            named_loops: matches!(standard, LanguageStandard::C2y | LanguageStandard::Gnu2y),
            selection_declarations: matches!(
                standard,
                LanguageStandard::C2y | LanguageStandard::Gnu2y
            ),
            static_assert_expressions: false,
            compound_literal_storage: c23_keyword,
            enumerators_have_enum_type: c23,
            conditional_pointers: crate::sema::PointerMerge::EXACT,
            compatible_tag_redefinitions: c23,
            control_statement_scopes: !c89,
            auto_type_inference: c23,
            empty_parens_are_prototype: c23,
            main_implicit_return_zero: standard.at_least_c99(),
            valueless_return_in_nonvoid: c89,
            value_return_in_void: false,
            inline_semantics: if c89 {
                InlineSemantics::SupressDef
            } else {
                InlineSemantics::ProvideDef
            },
            ms_extensions: false,
            microsoft_extensions: false,
            microsoft_compatibility: false,
            microsoft_anonymous_records: false,
            microsoft_integer_literals: MicrosoftIntegerLiterals::Rejected,
            gnu_floating_keywords: false,
            integer_literal_rules: IntegerLiteralRules::Standard,
            keyword_float80: false,
            fixed_point_keywords: true,
            x86_segment_keywords: false,
            nullability_keywords: false,
            trigraphs: !standard.is_gnu() && !c23,
            whitespace_line_splice: true,
            digraphs: !matches!(standard, LanguageStandard::C89),
            dollars_in_identifiers: true,
            blocks: false,
            defer_ts: false,
            pascal_strings: false,
            scope_token: true,
            elifdef_directives: c23 || standard.is_gnu(),
            gnu_inline_asm: true,
            gnu_asm_keywords: true,
        }
    }

    pub fn for_compiler(
        standard: LanguageStandard,
        flavor: CompilerFlavor,
        target: &crate::target_info::TargetInfo,
        microsoft: MicrosoftFlags,
        graphs: SourceGraphs,
    ) -> Self {
        let mut features = Self::new(standard);
        features.ms_extensions = flavor.is_msvc() && !microsoft.strict_ansi;
        features.trigraphs = graphs
            .trigraphs
            .unwrap_or(features.trigraphs && !flavor.is_msvc());
        features.digraphs = graphs.digraphs.unwrap_or(features.digraphs);
        features.dollars_in_identifiers = graphs
            .dollars
            .unwrap_or(!flavor.is_msvc() || features.ms_extensions);
        features.blocks = flavor.is_clang() && graphs.blocks.unwrap_or(false);
        features.defer_ts = flavor.is_clang() && graphs.defer_ts.unwrap_or(false);
        features.pascal_strings = flavor.is_clang() && graphs.pascal_strings.unwrap_or(false);
        if flavor.is_clang() {
            features.fixed_point_keywords = graphs.fixed_point.unwrap_or(false);
        }
        if flavor.is_gcc() && !standard.at_least_c23() {
            features.compound_literal_storage = Availability::Extension;
        }
        features.scope_token = !flavor.is_gcc() || standard.is_gnu() || standard.at_least_c23();
        features.elifdef_directives = match flavor {
            CompilerFlavor::Gcc => features.elifdef_directives,
            CompilerFlavor::Clang => true,
            CompilerFlavor::Msvc => standard.at_least_c23(),
        };
        (
            features.microsoft_extensions,
            features.microsoft_compatibility,
        ) = match flavor {
            CompilerFlavor::Msvc => (true, true),
            CompilerFlavor::Clang => {
                let windows_msvc =
                    target.environment == crate::target_info::TargetEnvironment::Msvc;
                let compatibility = microsoft
                    .compatibility
                    .unwrap_or(windows_msvc && microsoft.extensions != Some(false));
                (
                    compatibility || microsoft.extensions.unwrap_or(windows_msvc),
                    compatibility,
                )
            }
            CompilerFlavor::Gcc => (false, false),
        };
        features.microsoft_integer_literals = match flavor {
            CompilerFlavor::Msvc => MicrosoftIntegerLiterals::Wrapping,
            CompilerFlavor::Clang if features.microsoft_extensions => {
                MicrosoftIntegerLiterals::Checked {
                    int128: target.os == crate::target_info::TargetOs::Windows
                        && target.pointer_width >= 64,
                }
            }
            CompilerFlavor::Clang | CompilerFlavor::Gcc => MicrosoftIntegerLiterals::Rejected,
        };
        features.microsoft_anonymous_records = match flavor {
            CompilerFlavor::Msvc => true,
            CompilerFlavor::Clang => microsoft
                .anonymous_structs
                .unwrap_or(features.microsoft_extensions),
            CompilerFlavor::Gcc => microsoft.anonymous_structs.unwrap_or(false),
        };
        features.octal_prefix = !flavor.is_msvc();
        features.raw_string_literals =
            !flavor.is_msvc() && graphs.raw_strings.unwrap_or(features.raw_string_literals);
        features.whitespace_line_splice = !flavor.is_msvc();
        features.keyword_countof = !flavor.is_msvc();
        features.gnu_asm_keywords = !flavor.is_msvc();
        if flavor.is_msvc() {
            features.keyword_static_assert = Availability::Extension;
            features.integer_literal_rules = IntegerLiteralRules::Msvc;
        }
        features.nullability_keywords = matches!(flavor, CompilerFlavor::Clang);
        if flavor.is_gcc() {
            features.integer_literal_rules = IntegerLiteralRules::Gcc;
            features.static_assert_expressions = true;
            features.named_loops = true;
            features.identifier_utf8 = features.identifier_ucns;
            if features.identifier_list_definitions == Availability::Rejected {
                features.identifier_list_definitions = Availability::Extension;
            }
            if standard == LanguageStandard::Gnu99 {
                features.unicode_literal_prefixes = Availability::Extension;
            }
            // gcc drops _Atomic, and before c23 qualifiers of an array's elements, from `?:` pointers
            features.conditional_pointers = crate::sema::PointerMerge {
                array_element_quals: features.enumerators_have_enum_type,
                atomic: false,
            };
            features = features.with_gcc_keywords(
                standard,
                matches!(
                    target.family,
                    crate::target_info::TargetFamily::X86_64
                        | crate::target_info::TargetFamily::X86
                ),
            );
        }
        features
    }

    fn with_gcc_keywords(mut self, standard: LanguageStandard, x86: bool) -> Self {
        self.gnu_floating_keywords = true;
        self.keyword_float80 = x86;
        // gcc's -std=cNN implies -fno-asm, which unreserves the fixed-point keywords
        self.fixed_point_keywords = standard.is_gnu();
        self.x86_segment_keywords = x86 && standard.is_gnu();
        self
    }
}
