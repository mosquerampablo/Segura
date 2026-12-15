# frozen_string_literal: true

# Comprobador TCP de laboratorio. No explota el servicio ni acepta payloads.
class MetasploitModule < Msf::Auxiliary
  include Msf::Exploit::Remote::Tcp

  def initialize(info = {})
    super(
      update_info(
        info,
        'Name' => 'SSI Exercise 3 - Local TCP Check (Safe Scaffold)',
        'Description' => 'Comprueba una única conexión TCP en un laboratorio local. No explota ni envía payloads.',
        'License' => MSF_LICENSE,
        'Author' => ['MyLiveGame Lab'],
        'Notes' => {
          'Stability' => [CRASH_SERVICE_DOWN],
          'SideEffects' => [],
          'Reliability' => [],
        }
      )
    )

    register_options(
      [
        OptAddress.new('RHOST', [true, 'Host del servicio de laboratorio', '127.0.0.1']),
        OptPort.new('RPORT', [true, 'Puerto TCP local de laboratorio', 4200]),
      ]
    )
  end

  def run
    connect
    print_good("Conexión TCP establecida con #{datastore['RHOST']}:#{datastore['RPORT']}.")
  rescue Rex::ConnectionError => e
    print_error("No se pudo establecer la conexión: #{e.class}.")
  ensure
    disconnect
  end
end
