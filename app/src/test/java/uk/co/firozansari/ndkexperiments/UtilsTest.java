package uk.co.firozansari.ndkexperiments;

import static org.junit.Assert.assertArrayEquals;
import static org.junit.Assert.assertEquals;

import org.junit.Test;

public class UtilsTest {

    @Test
    public void decode_validBase64_returnsDecodedUtf8String() {
        assertEquals("Native5ecretP@ssw0rd2", Utils.decode("TmF0aXZlNWVjcmV0UEBzc3cwcmQy"));
    }

    @Test
    public void decode_trimsSurroundingWhitespace() {
        assertEquals("Hello", Utils.decode("  SGVsbG8= \n"));
    }

    @Test
    public void decode_invalidOrNullInput_returnsError() {
        assertEquals("Error", Utils.decode(null));
        assertEquals("Error", Utils.decode("   "));
        assertEquals("Error", Utils.decode("not-valid-base64!!!"));
    }

    @Test
    public void parseIntCsv_parsesValidNumbersWithSpaces() {
        assertArrayEquals(new int[]{12, -5, 0, 89}, Utils.parseIntCsv("12, -5, 0, 89"));
    }

    @Test(expected = IllegalArgumentException.class)
    public void parseIntCsv_blankInput_throws() {
        Utils.parseIntCsv("   ");
    }

    @Test(expected = IllegalArgumentException.class)
    public void parseIntCsv_nonNumericToken_throws() {
        Utils.parseIntCsv("1, two, 3");
    }

    @Test
    public void toHex_formatsUnsignedBytesUppercase() {
        byte[] input = new byte[]{0x00, 0x0F, (byte) 0xA5, (byte) 0xFF};
        assertEquals("00 0F A5 FF", Utils.toHex(input, input.length));
        assertEquals("00 0F", Utils.toHex(input, 2));
        assertEquals("", Utils.toHex(null, 4));
    }
}
