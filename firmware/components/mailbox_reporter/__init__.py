import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import esp32
from esphome.const import CONF_ID, CONF_URL

DEPENDENCIES = ["esp32", "wifi"]
MULTI_CONF = True
CONF_TOKEN = "token"
ns = cg.esphome_ns.namespace("mailbox_reporter")
MailboxReporter = ns.class_("MailboxReporter", cg.Component)


def https_url(value):
    value = cv.url(value)
    if not value.startswith("https://"):
        raise cv.Invalid("Mailbox events require HTTPS")
    return value


CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(MailboxReporter),
    cv.Required(CONF_URL): https_url,
    cv.Required(CONF_TOKEN): cv.All(cv.string_strict, cv.Length(min=32, max=128)),
}).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_url(config[CONF_URL]))
    cg.add(var.set_token(config[CONF_TOKEN]))
    esp32.request_http_client()
    esp32.require_certificate_bundle()
