# Running AmigaDOS commands and Shell variables, on top of src/system.c.
#
# AmigaOS 3 has no pipes between processes, so a command whose output Ruby
# reads writes it to a file in T: first, and a command Ruby feeds reads its
# input from such a file.  Commands run one at a time, to the end.

module Process
  # What $? holds after system, `cmd` or IO.popen.
  class Status
    attr_reader :command

    def initialize(command, rc)
      @command = command
      @rc = rc
    end

    # The command's return code: 0 OK, 5 WARN, 10 ERROR, 20 FAIL.
    def exitstatus
      @rc < 0 ? nil : @rc
    end

    def to_i
      @rc
    end

    def success?
      @rc < 0 ? nil : @rc == 0
    end

    def exited?
      @rc >= 0
    end

    def inspect
      "#<Process::Status: #{@command.inspect} #{@rc < 0 ? 'not run' : "rc #{@rc}"}>"
    end

    def to_s
      @rc < 0 ? "not run" : "rc #{@rc}"
    end
  end
end

module Amiga
  @tmp_count = 0

  class << self
    # One argument as AmigaDOS reads it: quoted when needed, with * as the
    # escape character inside quotes.
    def shell_quote(arg)
      s = arg.to_s
      return s if !s.empty? && s !~ /[ \t";*=]/
      '"' + s.gsub('*', '**').gsub('"', '*"').gsub("\n", '*N') + '"'
    end

    # cmd, or cmd with each extra argument quoted and added after it
    def command_line(cmd, args)
      args.empty? ? cmd.to_s : ([cmd.to_s] + args.map { |a| shell_quote(a) }).join(" ")
    end

    def tmp_name
      @tmp_count += 1
      "T:mruby-#{object_id.to_s(16)}-#{@tmp_count}"
    end

    # run a command line, set $? and return the return code (-1: not run)
    def run(line, input = nil, output = nil)
      rc = run_command(line, input, output)
      self.last_status = Process::Status.new(line, rc)
      rc
    end

    # run a command and return its output as a String
    def capture(line, input = nil)
      out = tmp_name
      begin
        run(line, input, out)
        File.exist?(out) ? File.open(out, "rb") { |f| f.read } || "" : ""
      ensure
        File.delete(out) if File.exist?(out)
      end
    end
  end
end

module Kernel
  # Runs an AmigaDOS command in a Shell, with this program's input and
  # output.  Returns true when it returned 0, false for any other return
  # code (5 WARN, 10 ERROR, 20 FAIL; see $?.exitstatus) and nil when it could
  # not be run at all.
  #
  #   system "List RAM:"
  #   system "Copy", "Work:My File", "RAM:"   # arguments are quoted for you
  module_function def system(cmd, *args)
    rc = Amiga.run(Amiga.command_line(cmd, args))
    rc < 0 ? nil : rc == 0
  end

  # The output of an AmigaDOS command, as a String.  $? has its return code.
  #
  #   `Version`   #=> "Kickstart 40.68, Workbench 45.194\n"
  module_function def `(cmd) #`
    Amiga.capture(cmd.to_s)
  end
end

class IO
  # IO.popen(cmd, "r") {|io| io.read }  reads what cmd writes
  # IO.popen(cmd, "w") {|io| io.puts "x" }  gives cmd what was written,
  #                                          when the block ends (or close)
  #
  # cmd is a String, or an Array of the command and its arguments.  The
  # command runs to its end before Ruby reads its output: without a block the
  # returned IO reads (or collects) through a file in T:.
  def self.popen(cmd, mode = "r", **opts, &block)
    line = cmd.is_a?(Array) ? Amiga.command_line(cmd[0], cmd[1..-1]) : cmd.to_s
    case mode
    when "r", "rb"
      out = Amiga.tmp_name
      Amiga.run(line, nil, out)
      io = Amiga::PipeReader.open(out, "rb")
    when "w", "wb"
      io = Amiga::PipeWriter.open(Amiga.tmp_name, "wb")
      io.command = line
    else
      raise NotImplementedError, "IO.popen mode #{mode.inspect} (only \"r\" or \"w\" on AmigaOS)"
    end
    return io unless block
    begin
      yield io
    ensure
      io.close unless io.closed?
    end
  end
end

module Amiga
  # the output file of a command run by IO.popen, deleted when closed
  class PipeReader < File
    def close
      name = path
      super
      File.delete(name) if File.exist?(name)
      nil
    end
  end

  # collects what is written, then runs the command with it as its input
  class PipeWriter < File
    attr_accessor :command

    def close
      name = path
      super
      begin
        Amiga.run(@command, name, nil)
      ensure
        File.delete(name) if File.exist?(name)
      end
      nil
    end
  end
end

# ENV: Shell variables.  ENV["x"] finds a local variable (Set) first, then a
# global one (SetEnv, a file in ENV:).  ENV["x"] = "y" sets a local variable
# of the Shell mruby runs in; mruby puts every variable it changed back when
# it ends, so the Shell does not keep them.  Commands that system runs see
# them while mruby runs.
ENV = Object.new
class << ENV
  def [](name)
    Amiga.getvar(name.to_s)
  end

  def []=(name, value)
    if value.nil?
      delete(name)
    else
      Amiga.setvar(name.to_s, value.to_s)
    end
    value
  end
  alias store []=

  def fetch(name, *default)
    v = self[name]
    return v if v
    return yield(name) if block_given?
    return default[0] unless default.empty?
    raise KeyError, "key not found: #{name.inspect}"
  end

  def key?(name)
    !self[name].nil?
  end
  alias include? key?
  alias has_key? key?
  alias member? key?

  def delete(name)
    old = self[name]
    Amiga.deletevar(name.to_s)
    old
  end

  # local variables, then the global ones in ENV: (not its subdirectories)
  def keys
    names = Amiga.local_var_names
    if Dir.exist?("ENV:")
      Dir.entries("ENV:").each do |n|
        next if n == "." || n == ".." || names.include?(n)
        names << n unless File.directory?("ENV:#{n}")
      end
    end
    names
  end

  def each
    return to_enum(:each) unless block_given?
    keys.each { |k| v = self[k]; yield k, v if v }
    self
  end
  alias each_pair each

  def to_h
    h = {}
    each { |k, v| h[k] = v }
    h
  end

  def values
    to_h.values
  end

  def inspect
    to_h.inspect
  end

  def to_s
    "ENV"
  end
end
