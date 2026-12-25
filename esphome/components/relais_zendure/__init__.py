"""Relais entre un Shelly Pro 3EM et une batterie Zendure (voir relais_zendure.h)."""

import esphome.codegen as cg
from esphome.components import socket
from esphome.components.esp32 import (
    add_idf_sdkconfig_option,
    include_builtin_idf_component,
    request_http_client,
)
import esphome.config_validation as cv
from esphome.const import CONF_ID

DEPENDENCIES = ["wifi", "esp32"]
AUTO_LOAD = ["socket"]

CONF_RELAIS_IP = "relais_ip"
CONF_SHELLY = "shelly"
CONF_BATTERIE = "batterie"
CONF_CANAL = "canal"
CONF_CLE = "cle"

relais_zendure_ns = cg.esphome_ns.namespace("relais_zendure")
RelaisZendure = relais_zendure_ns.class_("RelaisZendure", cg.Component)

CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(RelaisZendure),
            # Adresse que lit Zendure : celle du Wi-Fi du vrai Shelly, qui doit etre coupe.
            cv.Required(CONF_RELAIS_IP): cv.ipv4address,
            # Vrai Shelly, par son cable reseau.
            cv.Required(CONF_SHELLY): cv.ipv4address,
            cv.Required(CONF_BATTERIE): cv.ipv4address,
            cv.Optional(CONF_CANAL, default=0): cv.int_range(min=0, max=2),
            # Demandee par la page web et par rest_command pour les commandes.
            cv.Required(CONF_CLE): cv.All(cv.string_strict, cv.Length(min=8, max=100)),
        }
    ).extend(cv.COMPONENT_SCHEMA),
    cv.only_on_esp32,
    # 7 connexions au serveur web, 3 lectures simultanees.
    socket.consume_sockets(10, "relais_zendure"),
    socket.consume_sockets(1, "relais_zendure", socket.SocketType.TCP_LISTEN),
    socket.consume_sockets(2, "relais_zendure", socket.SocketType.UDP),
)


async def to_code(config):
    include_builtin_idf_component("esp_http_server")
    request_http_client()
    add_idf_sdkconfig_option("CONFIG_HTTPD_MAX_REQ_HDR_LEN", 1536)

    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_relais_ip(str(config[CONF_RELAIS_IP])))
    cg.add(var.set_shelly(str(config[CONF_SHELLY])))
    cg.add(var.set_batterie(str(config[CONF_BATTERIE])))
    cg.add(var.set_canal(config[CONF_CANAL]))
    cg.add(var.set_cle(config[CONF_CLE]))
