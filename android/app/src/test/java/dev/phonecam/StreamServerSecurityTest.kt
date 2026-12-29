package dev.phonecam

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class StreamServerSecurityTest {

    @Test
    fun parseRequestLine_validGet() {
        val parsed = StreamServer.parseRequestLine("GET /cmd?sync=1 HTTP/1.1")
        assertEquals(Triple("GET", "/cmd", "sync=1"), parsed)
    }

    @Test
    fun parseRequestLine_rejectsMalformed() {
        assertNull(StreamServer.parseRequestLine(""))
        assertNull(StreamServer.parseRequestLine("GET http://evil.com/ HTTP/1.1"))
        assertNull(StreamServer.parseRequestLine("GET / a b c"))
    }

    @Test
    fun parseQueryParams_handlesMalformedAndCapsCount() {
        val parsed = StreamServer.parseQueryParams("sync=1&bad=%ZZ&res=1920x1080")
        assertEquals("1", parsed["sync"])
        assertEquals("1920x1080", parsed["res"])
        assertFalse(parsed.containsKey("bad"))

        val many = (1..100).joinToString("&") { "k$it=v$it" }
        assertEquals(StreamServer.MAX_QUERY_PARAMS, StreamServer.parseQueryParams(many).size)
    }

    @Test
    fun isAllowedSameOrigin_blocksCrossOriginAndAllowsNativeClients() {
        // Native receiver (no Origin / Sec-Fetch-Site)
        assertTrue(StreamServer.isAllowedSameOrigin(mapOf("host" to "127.0.0.1:47470")))
        // Same-origin browser
        assertTrue(
            StreamServer.isAllowedSameOrigin(
                mapOf(
                    "host" to "192.168.1.5:47470",
                    "origin" to "http://192.168.1.5:47470",
                    "sec-fetch-site" to "same-origin",
                )
            )
        )
        // Cross-origin CSRF attempt
        assertFalse(
            StreamServer.isAllowedSameOrigin(
                mapOf(
                    "host" to "127.0.0.1:47470",
                    "origin" to "https://evil.example",
                    "sec-fetch-site" to "cross-site",
                )
            )
        )
        // Different port on localhost
        assertFalse(
            StreamServer.isAllowedSameOrigin(
                mapOf(
                    "host" to "127.0.0.1:47470",
                    "origin" to "http://127.0.0.1:8080",
                )
            )
        )
    }
}
