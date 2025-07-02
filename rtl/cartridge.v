/*
 * Copyright (c) 2025, Noel Lemouel
 * All rights reserved.
 */

module EXT_ROM_SHIM (

		// wishbone

		input wire          wishbone_CYC,
		input wire          wishbone_STB,
		input wire          wishbone_SEL,
		input wire          wishbone_WE,
		input wire  [14:0]  wishbone_ADR,
		input wire  [7:0]   wishbone_DAT_I,
		output wire [7:0]   wishbone_DAT_O,
		output wire         wishbone_ACK,
		output wire         wishbone_ERR,

		// cartridge ROM port

		output wire         ext_CYC,
		output wire         ext_STB,
		output wire         ext_SEL,
		output wire         ext_WE,
		output wire [14:0]  ext_ADR,
		output wire [7:0]   ext_DAT_O,
		input wire  [7:0]   ext_DAT_I,
		input wire          ext_ACK,
		input wire          ext_ERR
	);

	assign ext_CYC = wishbone_CYC;
	assign ext_STB = wishbone_STB;
	assign ext_SEL = wishbone_SEL;
	assign ext_WE = wishbone_WE;
	assign ext_ADR = wishbone_ADR;
	assign ext_DAT_O = wishbone_DAT_I;
	assign wishbone_DAT_O = ext_DAT_I;
	assign wishbone_ACK = ext_ACK;
	assign wishbone_ERR = ext_ERR;

endmodule

module EXT_RAM_SHIM (

		// wishbone

		input wire          wishbone_CYC,
		input wire          wishbone_STB,
		input wire          wishbone_SEL,
		input wire          wishbone_WE,
		input wire  [12:0]  wishbone_ADR,
		input wire  [7:0]   wishbone_DAT_I,
		output wire [7:0]   wishbone_DAT_O,
		output wire         wishbone_ACK,
		output wire         wishbone_ERR,

		// cartridge RAM port

		output wire         ext_CYC,
		output wire         ext_STB,
		output wire         ext_SEL,
		output wire         ext_WE,
		output wire [12:0]  ext_ADR,
		output wire [7:0]   ext_DAT_O,
		input wire  [7:0]   ext_DAT_I,
		input wire          ext_ACK,
		input wire          ext_ERR
	);

	assign ext_CYC = wishbone_CYC;
	assign ext_STB = wishbone_STB;
	assign ext_SEL = wishbone_SEL;
	assign ext_WE = wishbone_WE;
	assign ext_ADR = wishbone_ADR;
	assign ext_DAT_O = wishbone_DAT_I;
	assign wishbone_DAT_O = ext_DAT_I;
	assign wishbone_ACK = ext_ACK;
	assign wishbone_ERR = ext_ERR;

endmodule

module cartridge (

		input wire          CLK,
		input wire          RST,

		// 16 kiB ROM on-chip data path

		input wire          EXT_ROM_CYC,
		input wire          EXT_ROM_STB,
		output wire         EXT_ROM_ACK,
		input wire          EXT_ROM_WE,

		input wire  [7:0]   EXT_ROM_DAT_I,
		output wire [7:0]   EXT_ROM_DAT_O,

		input wire  [14:0]  EXT_ROM_ADR,

		// 8 kiB RAM on-chip data path

		input wire          EXT_RAM_CYC,
		input wire          EXT_RAM_STB,
		output wire         EXT_RAM_ACK,
		input wire          EXT_RAM_WE,

		input wire  [7:0]   EXT_RAM_DAT_I,
		output wire [7:0]   EXT_RAM_DAT_O,

		input wire  [12:0]  EXT_RAM_ADR,

		// cartridge async. bus (GB/GBC only) - off-chip

		// PHI = debug signal only, not H/W accurate
		// unused by (nearly all) cartridges

		inout wire          cartridge_PHI,
		inout wire          cartridge_nCS,
		inout wire          cartridge_nRD,
		inout wire          cartridge_nWR,
		inout wire [15:0]   cartridge_A,
		inout wire  [7:0]   cartridge_D,

		// AP H/W control - off-chip

		output wire         AP_LV_bank0_CTL,
		output wire         AP_LV_bank1_CTL,
		output wire         AP_LV_bank2_CTL,
		output wire         AP_LV_bank3_CTL
	);

	// LITEX <-> ROM port

	reg ROM_PORT_ACK = 0;
	assign EXT_ROM_ACK = ROM_PORT_ACK;

	reg [7:0] ROM_PORT_DAT_O = 0;
	assign EXT_ROM_DAT_O = ROM_PORT_DAT_O;

	// LITEX <-> RAM port

	reg RAM_PORT_ACK = 0;
	assign EXT_RAM_ACK = RAM_PORT_ACK;

	reg [7:0] RAM_PORT_DAT_O = 0;
	assign EXT_RAM_DAT_O = RAM_PORT_DAT_O;

	// cartridge

	reg [15:0] A = {1'b1, 15'b0};

	assign cartridge_A = RST ? 16'bz : A;
	assign AP_LV_bank2_CTL = ~RST;
	assign AP_LV_bank3_CTL = ~RST;

	reg [7:0] DI = 8'h0;
	reg [7:0] DO = 8'h0;

	reg OE = 0;

	assign cartridge_D = (~RST & OE) ? DO : 8'bz;

	reg LV_BANK1_CTL = 0;

	assign AP_LV_bank1_CTL = ~RST & LV_BANK1_CTL;

	reg PHI = 0;
	assign cartridge_PHI = PHI;

	reg nWR = 1;
	assign cartridge_nWR = nWR;

	reg nRD = 1;
	assign cartridge_nRD = nRD;

	reg nCS = 1;
	assign cartridge_nCS = nCS;

	assign AP_LV_bank0_CTL = 1;

	// state machine

	reg RR = 0;

	localparam WB_POLL = 'hf0;
	localparam WB_ACK = 'he0;
	localparam WB_DONE = 'hd0;

	reg [4:0] waitstate = 0;

	localparam WAITSTATE = 'd5;	// delay slot = (1/peripheral_clock) * (WAITSTATE + 2) = 134+ns @ 52.12MHz

	localparam CART_CYCLE_0_A = 'd3;
	localparam CART_CYCLE_0_B = 'd4;

	localparam CART_CYCLE_1_A = 'd5;
	localparam CART_CYCLE_1_B = 'd6;

	localparam CART_CYCLE_2_A = 'd7;
	localparam CART_CYCLE_2_B = 'd8;

	localparam CART_CYCLE_3_A = 'd9;
	localparam CART_CYCLE_3_B = 'd10;

	localparam CART_CYCLE_4_A = 'd11;
	localparam CART_CYCLE_4_B = 'd12;

	localparam CART_CYCLE_5_A = 'd13;
	localparam CART_CYCLE_5_B = 'd14;

	localparam CART_CYCLE_6_A = 'd15;
	localparam CART_CYCLE_6_B = 'd16;

	localparam CART_CYCLE_7_A = 'd17;
	localparam CART_CYCLE_7_B = 'd18;

	reg [7:0] state = WB_POLL;

	always @(posedge CLK) begin
		if (RST) begin
			// ROM
			ROM_PORT_ACK = 0;
			ROM_PORT_DAT_O = 0;
			// RAM
			RAM_PORT_ACK = 0;
			RAM_PORT_DAT_O = 0;
			// cartridge
			PHI = 0;
			nWR = 1;
			nRD = 1;
			nCS = 1;
			// ...
			A = {1'b1, 15'b0};
			// ...
			OE = 0;
			DI[7:0] = 0;
			DO[7:0] = 0;
			LV_BANK1_CTL = 0;
			// state machine
			RR = 0;
			state = WB_POLL;
			waitstate = 0;
		end else begin
			case (state)

				// LiteX DualPort bridge interface (on-chip)

				WB_POLL: begin
					if(RR == 0) begin
						if(EXT_ROM_CYC && EXT_ROM_STB) begin
							A[14:0] <= EXT_ROM_ADR;
							state <= CART_CYCLE_0_A;
						end
					end else begin
						if(EXT_RAM_CYC && EXT_RAM_STB) begin
							A <= {3'b101, EXT_RAM_ADR};
							state <= CART_CYCLE_0_A;
						end
					end
					RR <= ~RR;
				end
				WB_ACK: begin
					if(RR) begin
						ROM_PORT_ACK <= 1;
					end else begin
						RAM_PORT_ACK <= 1;
					end
					state <= WB_DONE;
				end
				WB_DONE: begin
					if(RR) begin
						ROM_PORT_ACK <= 0;
					end else begin
						RAM_PORT_ACK <= 0;
					end
						state <= WB_POLL;
				end

				// cartridge interface (off-chip)

				// cartridge bus cycle slot 0

				CART_CYCLE_0_A: begin
					if (waitstate == 0) begin
						PHI <= 1;
						if(RR) begin
							if(EXT_ROM_WE == 0) begin
								nRD <= 0;
							end
						end else begin
							if(EXT_RAM_WE == 0) begin
								nRD <= 0;
							end
						end
					end
					if (waitstate == WAITSTATE) begin
						state <= CART_CYCLE_0_B;
					end
					waitstate <= waitstate + 1;
				end

				CART_CYCLE_0_B: begin
					waitstate <= 0;
					state <= CART_CYCLE_1_A;
				end

				// cartridge bus cycle slot 1

				CART_CYCLE_1_A: begin
					if (waitstate == 0) begin
						PHI <= 0;
						// latch out A0-A14...
					end
					if (waitstate == WAITSTATE) begin
						state <= CART_CYCLE_1_B;
					end
					waitstate <= waitstate + 1;
				end

				CART_CYCLE_1_B: begin
					waitstate <= 0;
					state <= CART_CYCLE_2_A;
				end

				// cartridge bus cycle slot 2

				CART_CYCLE_2_A: begin
					if (waitstate == 0) begin
						PHI <= 1;
						if(RR) begin
							A[15] <= 0;
						end else begin
							nCS <= 0;
						end
					end
					if (waitstate == WAITSTATE) begin
						state <= CART_CYCLE_2_B;
					end
					waitstate <= waitstate + 1;
				end

				CART_CYCLE_2_B: begin
					waitstate <= 0;
					state <= CART_CYCLE_3_A;
				end

				// cartridge bus cycle slot 3

				CART_CYCLE_3_A: begin
					if (waitstate == 0) begin
						PHI <= 0;
					end
					if (waitstate == WAITSTATE) begin
						state <= CART_CYCLE_3_B;
					end
					waitstate <= waitstate + 1;
				end

				CART_CYCLE_3_B: begin
					waitstate <= 0;
					state <= CART_CYCLE_4_A;
				end

				// cartridge bus cycle slot 4

				CART_CYCLE_4_A: begin
					if (waitstate == 0) begin
						PHI <= 1;
						if(RR) begin
							if(EXT_ROM_WE) begin
								nWR <= 0;
								DO <= EXT_ROM_DAT_I;
								LV_BANK1_CTL <= 1; // INPUT LV side (from FPGA) -> OUTPUT @ GAMEPAK side
							end
						end else begin
							if(EXT_RAM_WE) begin
								nWR <= 0;
								DO <= EXT_RAM_DAT_I;
								LV_BANK1_CTL <= 1; // INPUT LV side (from FPGA) -> OUTPUT @ GAMEPAK side
							end
						end
					end
					if (waitstate == WAITSTATE) begin
						state <= CART_CYCLE_4_B;
					end
					waitstate <= waitstate + 1;
				end

				CART_CYCLE_4_B: begin
					waitstate <= 0;
					state <= CART_CYCLE_5_A;
				end

				// cartridge bus cycle slot 5

				CART_CYCLE_5_A: begin
					if (waitstate == 0) begin
						PHI <= 0;
						if(RR) begin
							if(EXT_ROM_WE) begin
								OE = 1;	// OUTPUT D @ FPGA
							end
						end else begin
							if(EXT_RAM_WE) begin
								OE = 1;	// OUTPUT D @ FPGA
							end
						end
					end
					if (waitstate == WAITSTATE) begin
						state <= CART_CYCLE_5_B;
					end
					waitstate <= waitstate + 1;
				end

				CART_CYCLE_5_B: begin
					waitstate <= 0;
					state <= CART_CYCLE_6_A;
				end

				// cartridge bus cycle slot 6

				CART_CYCLE_6_A: begin
					if (waitstate == 0) begin
						PHI <= 1;
						// latch in D0-D7...
						DI <= cartridge_D;
					end
					if (waitstate == WAITSTATE) begin
						state <= CART_CYCLE_6_B;
					end
					waitstate <= waitstate + 1;
				end

				CART_CYCLE_6_B: begin
					waitstate <= 0;
					state <= CART_CYCLE_7_A;
				end

				// cartridge bus cycle slot 7

				CART_CYCLE_7_A: begin
					if (waitstate == 0) begin
						PHI <= 0;
						if(RR) begin
							if(EXT_ROM_WE) begin
								nWR <= 1;	// LH5164AH-10 - tDW = 40 ns
							end
						end else begin
							if(EXT_RAM_WE) begin
								nWR <= 1;	// LH5164AH-10 - tDW = 40 ns
							end
						end
					end
					if (waitstate == (WAITSTATE-1)) begin	// LH5164AH-10 - tDH = 0 ns
						if(RR) begin
							if(EXT_ROM_WE) begin
								OE = 0;	// INPUT/HI-Z D @ FPGA
							end
						end else begin
							if(EXT_RAM_WE) begin
								OE = 0;	// INPUT/HI-Z D @ FPGA
							end
						end
					end
					if (waitstate == WAITSTATE) begin
						state <= CART_CYCLE_7_B;
					end
					waitstate <= waitstate + 1;
				end

				CART_CYCLE_7_B: begin
					if(RR) begin
						A[15] <= 1;
						if(EXT_ROM_WE) begin
							LV_BANK1_CTL <= 0; // OUTPUT LV side (to FPGA) <- INPUT/HI-Z / GAMEPAK side
						end else begin
							ROM_PORT_DAT_O <= DI;
							nRD <= 1;
						end
					end else begin
						nCS <= 1;
						if(EXT_RAM_WE) begin
							LV_BANK1_CTL <= 0; // OUTPUT LV side (to FPGA) <- INPUT/HI-Z / GAMEPAK side
						end else begin
							RAM_PORT_DAT_O <= DI;
							nRD <= 1;
						end
					end
					waitstate <= 0;
					state <= WB_ACK;
				end
			endcase
		end
	end
endmodule
