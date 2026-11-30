library IEEE;
use IEEE.std_logic_1164.all;
use IEEE.numeric_std.all;

entity my_hcsr04 is
port(
    clk         : in  std_logic;   -- 100 MHz
    reset       : in  std_logic;
    echo        : in  std_logic;
    dist_mm     : out std_logic_vector(15 downto 0);
    fuera_rango : out std_logic;
    trigger     : out std_logic
);
end my_hcsr04;

architecture Behavioral of my_hcsr04 is

    signal reloj_1mhz    : integer range 0 to 99;
    signal cont_us_ciclo : integer range 0 to 100000;
    signal cont_us_echo  : integer range 0 to 40000;

    type estado_nombre_hcsr04 is (INICIO, ESPERA_DIVISION, DISPARO, ESPERA_ECHO, CUENTA_ECHO, AGUANTA);
    signal estado : estado_nombre_hcsr04;

    signal divisor_valido   : std_logic;
    signal divisor          : std_logic_vector(15 downto 0);
    signal dividendo_valido : std_logic;
    signal dividendo        : std_logic_vector(31 downto 0);
    signal cociente_valido  : std_logic;
    signal cociente         : std_logic_vector(47 downto 0);

    signal fuera_int        : std_logic;   -- flag de la medida en curso
    signal echo_s1, echo_s2 : std_logic;   -- sincronizador de echo

    component div_gen_0 is
    port (
        aclk                   : in  std_logic;
        s_axis_divisor_tvalid  : in  std_logic;
        s_axis_divisor_tdata   : in  std_logic_vector(15 downto 0);
        s_axis_dividend_tvalid : in  std_logic;
        s_axis_dividend_tdata  : in  std_logic_vector(31 downto 0);
        m_axis_dout_tvalid     : out std_logic;
        m_axis_dout_tdata      : out std_logic_vector(47 downto 0)
    );
    end component;

begin

div_gen_0_inst: div_gen_0
port map (
    aclk                   => clk,
    s_axis_divisor_tvalid  => divisor_valido,
    s_axis_divisor_tdata   => divisor,
    s_axis_dividend_tvalid => dividendo_valido,
    s_axis_dividend_tdata  => dividendo,
    m_axis_dout_tvalid     => cociente_valido,
    m_axis_dout_tdata      => cociente
);

-- Sincronizador de echo (señal externa asíncrona)
process(clk)
begin
    if rising_edge(clk) then
        echo_s1 <= echo;
        echo_s2 <= echo_s1;
    end if;
end process;

-- Tick de 1 us: 100 ciclos (0..99)
process(clk)
begin
    if rising_edge(clk) then
        if reset = '1' or reloj_1mhz = 99 then
            reloj_1mhz <= 0;
        else
            reloj_1mhz <= reloj_1mhz + 1;
        end if;
    end if;
end process;

process(clk)
begin
    if rising_edge(clk) then
        -- por defecto los tvalid de entrada valen 0 -> pulso de 1 ciclo
        divisor_valido   <= '0';
        dividendo_valido <= '0';

        if reset = '1' then
            estado        <= INICIO;
            cont_us_ciclo <= 0;
            cont_us_echo  <= 0;
            fuera_int     <= '0';
            fuera_rango   <= '0';
            dist_mm       <= (others => '0');
            dividendo     <= (others => '0');
            divisor       <= (others => '0');

        -- ESPERA_DIVISION se evalúa en CADA ciclo de clk para no perder el tvalid
        elsif estado = ESPERA_DIVISION then
            if cociente_valido = '1' then
                dist_mm <= cociente(31 downto 16);   -- 16 LSB del cociente (47..16)
                estado  <= DISPARO;
            end if;

        elsif reloj_1mhz = 0 then
            case estado is

            when INICIO =>
                dividendo        <= std_logic_vector(to_unsigned(cont_us_echo*10, 32));
                divisor          <= std_logic_vector(to_unsigned(58, 16));
                dividendo_valido <= '1';
                divisor_valido   <= '1';
                fuera_rango      <= fuera_int;   -- se publica junto con su distancia
                cont_us_ciclo    <= 0;
                cont_us_echo     <= 0;
                fuera_int        <= '0';
                estado           <= ESPERA_DIVISION;

            when DISPARO =>                      -- trigger de 10 us
                cont_us_ciclo <= cont_us_ciclo + 1;
                if cont_us_ciclo >= 10-1 then
                    estado <= ESPERA_ECHO;
                end if;

            when ESPERA_ECHO =>
                cont_us_ciclo <= cont_us_ciclo + 1;
                if echo_s2 = '1' then
                    estado <= CUENTA_ECHO;
                elsif cont_us_ciclo >= (10+38000)-1 then
                    fuera_int <= '1';
                    estado    <= AGUANTA;
                end if;

            when CUENTA_ECHO =>
                cont_us_ciclo <= cont_us_ciclo + 1;
                if echo_s2 = '0' then
                    estado <= AGUANTA;
                elsif cont_us_ciclo >= (10+38000)-1 then
                    fuera_int <= '1';
                    estado    <= AGUANTA;
                else
                    cont_us_echo <= cont_us_echo + 1;
                end if;

            when AGUANTA =>                      -- ciclo total ~70 ms
                cont_us_ciclo <= cont_us_ciclo + 1;
                if cont_us_ciclo >= (10+70000)-1 then
                    estado <= INICIO;
                end if;

            when others =>
                estado <= INICIO;
            end case;
        end if;
    end if;
end process;

trigger <= '1' when estado = DISPARO else '0';

end Behavioral;