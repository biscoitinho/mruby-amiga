MRuby::Gem::Specification.new('mruby-amiga-system') do |spec|
  spec.license = 'MIT'
  spec.authors = ['mruby AmigaOS port']
  spec.summary = 'system, backticks, IO.popen and ENV on AmigaOS (SystemTagList, Shell variables)'
  spec.add_dependency 'mruby-io', core: 'mruby-io'
  spec.add_dependency 'mruby-dir', core: 'mruby-dir'
end
