MRuby::Gem::Specification.new('mruby-amiga-startup') do |spec|
  spec.license = 'MIT'
  spec.authors = ['mruby AmigaOS port']
  spec.summary = 'AmigaOS startup glue: a large enough stack and a usable C locale'

  # Every program gets the objects in startup/, linked in through --wrap:
  #   amiga_stack.c   main() runs on a 256 KB stack (__wrap_main)
  #   amiga_locale.c  localeconv() always has a decimal point (__wrap_localeconv)
  # Kept out of src/ (and so out of libmruby), each object becomes a
  # prerequisite of every program, which links it in: mrbc too, which does
  # not link libmruby.
  build = spec.build
  objs = %w[amiga_stack amiga_locale].map do |name|
    src = "#{spec.dir}/startup/#{name}.c"
    obj = objfile("#{spec.build_dir}/startup/#{name}")
    file obj => src do |t|
      build.cc.run t.name, t.prerequisites.first
    end
    obj
  end
  build.linker.flags << '-Wl,--wrap=main' << '-Wl,--wrap=localeconv'

  # a program's link takes its prerequisites as objects
  %w[mruby mirb mrbc mrbtest].each do |bin|
    file build.exefile("#{build.build_dir}/bin/#{bin}") => objs
  end
end
